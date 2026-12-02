/*
 * jffs2 on-disk structure generator for mtd
 *
 * Copyright (C) 2008 Felix Fietkau <nbd@nbd.name>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License v2
 * as published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * Based on:
 *   JFFS2 -- Journalling Flash File System, Version 2.
 *   Copyright © 2001-2007 Red Hat, Inc.
 *   Created by David Woodhouse <dwmw2@infradead.org>
 */
#include <sys/types.h>
#include <errno.h>
#include <sys/stat.h>
#include <stdint.h>
#include <stdio.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>
#include <endian.h>
#include <mtd/mtd-user.h>
#include "jffs2.h"
#include "crc32.h"
#include "mtd.h"
#include "mtd_jffs2_io.h"
#include "mtd_fixup_policy.h"

#define PAD(x) (((x)+3)&~3)

#if BYTE_ORDER == BIG_ENDIAN
# define CLEANMARKER "\x19\x85\x20\x03\x00\x00\x00\x0c\xf0\x60\xdc\x98"
#else
# define CLEANMARKER "\x85\x19\x03\x20\x0c\x00\x00\x00\xb1\xb0\x1e\xe4"
#endif

static int last_ino = 0;
static int last_version = 0;
static char *buf = NULL;
static int ofs = 0;
static int outfd = -1;
static int mtdofs = 0;
static int target_ino = 0;
static int io_error = 0;

static void record_io_error(void)
{
	if (!io_error)
		io_error = errno ? errno : EIO;
	errno = io_error;
}

static void prep_eraseblock(void);

static int write_output_eraseblock(size_t datasize, int nand_pages)
{
	int bad_block;
	size_t page_size = 0;
	if (erasesize <= 0 || mtdsize < erasesize || mtdofs < 0) { errno = EINVAL; return -1; }
	if (nand_pages && writesize < 0) { errno = EINVAL; return -1; }
	if (nand_pages && writesize > 0) page_size = (size_t)writesize;
	/* Bound the partition before querying another bad-block marker. */
	while (mtdofs <= mtdsize - erasesize) {
		bad_block = mtd_block_is_bad(outfd, mtdofs);
		if (bad_block < 0) { if (errno == 0) errno = EIO; return -1; }
		if (bad_block == 0) break;
		if (!quiet) fprintf(stderr, "\nSkipping bad block at 0x%08x   ", mtdofs);
		if (lseek(outfd, erasesize, SEEK_CUR) < 0) return -1;
		mtdofs += erasesize;
	}
	if (mtdofs > mtdsize - erasesize) { errno = ENOSPC; return -1; }
	if (mtd_jffs2_flush_eraseblock(mtd_erase_block, write, lseek, outfd,
			mtdofs, buf, (size_t)erasesize, page_size,
			datasize) < 0)
		return -1;
	mtdofs += erasesize;
	return 0;
}
static void pad_jffs2(int size, size_t datasize)
{
	if (io_error) return;
	if ((ofs % size == 0) && (ofs < erasesize)) return;
	if (ofs < erasesize) {
		memset(buf + ofs, 0xff, (size - (ofs % size)));
		ofs += (size - (ofs % size));
	}
	ofs = ofs % erasesize;
	if (ofs == 0 && write_output_eraseblock(datasize, 1) < 0) record_io_error();
}
static void pad(int size)
{
	if (io_error) return;
	if ((ofs % size == 0) && (ofs < erasesize)) return;
	if (ofs < erasesize) {
		memset(buf + ofs, 0xff, (size - (ofs % size)));
		ofs += (size - (ofs % size));
	}
	ofs = ofs % erasesize;
	if (ofs == 0 && write_output_eraseblock(0, 0) < 0) record_io_error();
}

static inline int rbytes(void)
{
	return erasesize - (ofs % erasesize);
}


static inline void add_data(char *ptr, int len)
{
	if (io_error) return;
	if (ofs + len > erasesize) {
		pad(erasesize);
		if (io_error) return;
		prep_eraseblock();
	}
	if (io_error) return;
	memcpy(buf + ofs, ptr, len);
	ofs += len;
}

static void prep_eraseblock(void)
{
	if (io_error || ofs > 0) return;
	add_data(CLEANMARKER, sizeof(CLEANMARKER) - 1);
}

static int add_dirent(const char *name, const char type, int parent)
{
	struct jffs2_raw_dirent *de;

	if (io_error)
		return -1;
	if (ofs - erasesize < sizeof(struct jffs2_raw_dirent) + strlen(name))
		pad(erasesize);
	if (io_error)
		return -1;

	prep_eraseblock();
	if (io_error)
		return -1;
	last_ino++;
	memset(buf + ofs, 0, sizeof(struct jffs2_raw_dirent));
	de = (struct jffs2_raw_dirent *) (buf + ofs);

	de->magic = JFFS2_MAGIC_BITMASK;
	de->nodetype = JFFS2_NODETYPE_DIRENT;
	de->type = type;
	de->name_crc = crc32(0, name, strlen(name));
	de->ino = last_ino++;
	de->pino = parent;
	de->totlen = sizeof(*de) + strlen(name);
	de->hdr_crc = crc32(0, (void *) de, sizeof(struct jffs2_unknown_node) - 4);
	de->version = last_version++;
	de->mctime = 0;
	de->nsize = strlen(name);
	de->node_crc = crc32(0, (void *) de, sizeof(*de) - 8);
	memcpy(de->name, name, strlen(name));

	ofs += sizeof(struct jffs2_raw_dirent) + de->nsize;
	pad(4);
	if (io_error)
		return -1;

	return de->ino;
}

static int add_dir(const char *name, int parent)
{
	struct jffs2_raw_inode ri;
	int inode;

	inode = add_dirent(name, IFTODT(S_IFDIR), parent);
	if (inode < 0 || io_error)
		return -1;

	if (rbytes() < sizeof(ri))
		pad(erasesize);
	if (io_error)
		return -1;
	prep_eraseblock();
	if (io_error)
		return -1;

	memset(&ri, 0, sizeof(ri));
	ri.magic = JFFS2_MAGIC_BITMASK;
	ri.nodetype = JFFS2_NODETYPE_INODE;
	ri.totlen = sizeof(ri);
	ri.hdr_crc = crc32(0, &ri, sizeof(struct jffs2_unknown_node) - 4);

	ri.ino = inode;
	ri.mode = S_IFDIR | 0755;
	ri.uid = ri.gid = 0;
	ri.atime = ri.ctime = ri.mtime = 0;
	ri.isize = ri.csize = ri.dsize = 0;
	ri.version = 1;
	ri.node_crc = crc32(0, &ri, sizeof(ri) - 8);
	ri.data_crc = 0;

	add_data((char *) &ri, sizeof(ri));
	pad(4);
	if (io_error)
		return -1;
	return inode;
}

static int add_file(const char *name, int parent, uint32_t *source_size)
{
	uint32_t f_offset = 0;
	int inode, fd, result = -1;
	ssize_t bytes_read;
	struct jffs2_raw_inode ri;
	struct stat st;
	char wbuf[4096];
	const char *fname;

	if (!source_size || io_error) {
		if (!source_size && !io_error) {
			errno = EINVAL;
			record_io_error();
		}
		return -1;
	}
	*source_size = 0;

	fd = mtd_jffs2_open_source(open, name);
	if (fd < 0) {
		fprintf(stderr, "Could not open JFFS2 source file %s\n", name);
		record_io_error();
		return -1;
	}
	if (mtd_jffs2_get_source_size(fstat, fd, &st, source_size) < 0) {
		fprintf(stderr, "Could not stat JFFS2 source file %s\n", name);
		record_io_error();
		goto close_input;
	}

	fname = strrchr(name, '/');
	if (fname)
		fname++;
	else
		fname = name;

	inode = add_dirent(fname, IFTODT(S_IFREG), parent);
	if (inode < 0 || io_error)
		goto close_input;

	memset(&ri, 0, sizeof(ri));
	ri.magic = JFFS2_MAGIC_BITMASK;
	ri.nodetype = JFFS2_NODETYPE_INODE;
	ri.ino = inode;
	ri.mode = st.st_mode;
	ri.uid = ri.gid = 0;
	ri.atime = st.st_atime;
	ri.ctime = st.st_ctime;
	ri.mtime = st.st_mtime;
	ri.isize = *source_size;
	ri.compr = 0;
	ri.usercompr = 0;

	for (;;) {
		int len = rbytes() - sizeof(ri);

		while (len <= 128) {
			pad(erasesize);
			if (io_error)
				goto close_input;
			prep_eraseblock();
			if (io_error)
				goto close_input;
			len = rbytes() - sizeof(ri);
		}
		if (len > (int)sizeof(wbuf))
			len = sizeof(wbuf);

		bytes_read = mtd_jffs2_read_source(read, fd, wbuf, (size_t)len);
		if (bytes_read < 0) {
			record_io_error();
			goto close_input;
		}
		if (bytes_read == 0) {
			if (f_offset != *source_size) {
				errno = EIO;
				record_io_error();
				goto close_input;
			}
			break;
		}
		if ((uint64_t)f_offset + (uint64_t)bytes_read > *source_size) {
			errno = EFBIG;
			record_io_error();
			goto close_input;
		}

		len = (int)bytes_read;
		ri.totlen = sizeof(ri) + len;
		ri.hdr_crc = crc32(0, &ri, sizeof(struct jffs2_unknown_node) - 4);
		ri.version = ++last_version;
		ri.offset = f_offset;
		ri.csize = ri.dsize = len;
		ri.node_crc = crc32(0, &ri, sizeof(ri) - 8);
		ri.data_crc = crc32(0, wbuf, len);
		f_offset += (uint32_t)len;
		add_data((char *) &ri, sizeof(ri));
		add_data(wbuf, len);
		if (io_error)
			goto close_input;
		pad(4);
		if (io_error)
			goto close_input;
		prep_eraseblock();
		if (io_error)
			goto close_input;
	}

	result = 0;

close_input:
	if (mtd_jffs2_close_source(close, fd, io_error) < 0 && !io_error)
		record_io_error();
	if (io_error) {
		errno = io_error;
		return -1;
	}
	return result;
}

int mtd_replace_jffs2(const char *mtd, int fd, int ofs, const char *filename)
{
	int result = -1, saved_error;
	(void)mtd;
	io_error = 0;
	if (erasesize <= 0) { errno = EINVAL; return -1; }
	outfd = fd;
	mtdofs = ofs;
	buf = malloc(erasesize);
	if (!buf) { record_io_error(); return -1; }
	target_ino = 1;
	if (!last_ino) last_ino = 1;
	{
		uint32_t source_size;
		if (add_file(filename, target_ino, &source_size) < 0)
			goto done;
		if (mtdtype == MTD_NANDFLASH)
			pad_jffs2(erasesize, source_size);
		else
			pad(erasesize);
	}
	if (io_error) goto done;
	add_data(JFFS2_EOF, sizeof(JFFS2_EOF) - 1);
	pad(erasesize);
	if (io_error) goto done;
	result = mtdofs - ofs;
done:
	saved_error = io_error;
	free(buf);
	buf = NULL;
	if (saved_error) { errno = saved_error; return -1; }
	return result;
}
void mtd_parse_jffs2data(const char *buf, const char *dir)
{
	struct jffs2_unknown_node *node = (struct jffs2_unknown_node *) buf;
	unsigned int ofs = 0;

	while (ofs < erasesize) {
		node = (struct jffs2_unknown_node *) (buf + ofs);
		if (node->magic != 0x1985)
			break;

		ofs += PAD(node->totlen);
		if (node->nodetype == JFFS2_NODETYPE_DIRENT) {
			struct jffs2_raw_dirent *de = (struct jffs2_raw_dirent *) node;

			/* is this the right directory name and is it a subdirectory of / */
			if (*dir && (de->pino == 1) && !strncmp((char *) de->name, dir, de->nsize))
				target_ino = de->ino;

			/* store the last inode and version numbers for adding extra files */
			if (last_ino < de->ino)
				last_ino = de->ino;
			if (last_version < de->version)
				last_version = de->version;
		}
	}
}

int mtd_write_jffs2(const char *mtd, const char *filename, const char *dir)
{
	int err = -1, fdeof = 0, saved_error = 0;
	int read_status;
	io_error = 0;
	mtdofs = 0;
	outfd = mtd_check_open(mtd);
	if (outfd < 0) return -1;
	if (erasesize <= 0) { errno = EINVAL; goto done; }
	if (quiet < 2) fprintf(stderr, "Appending %s to jffs2 partition %s\n", filename, mtd);
	buf = malloc(erasesize);
	if (!buf) { record_io_error(); goto done; }
	if (!*dir) target_ino = 1;
	for (;;) {
		struct jffs2_unknown_node *node = (struct jffs2_unknown_node *)buf;
		read_status = mtd_jffs2_read_eraseblock(read, outfd, buf,
						       (size_t)erasesize);
		if (read_status > 0) {
			fdeof = 1;
			break;
		}
		if (read_status < 0)
			goto done;
		mtdofs += erasesize;
		if (node->magic == 0x8519) {
			fprintf(stderr, "Error: wrong endianness filesystem\n");
			errno = EILSEQ;
			goto done;
		}
		if (node->magic != 0x1985) break;
		mtd_parse_jffs2data(buf, dir);
	}
	if (fdeof) {
		fprintf(stderr, "Error: No room for additional data\n");
		goto done;
	}
	mtdofs -= erasesize;
	{
		off_t seek_result = lseek(outfd, (off_t)mtdofs, SEEK_SET);
		if (seek_result < 0 || seek_result != (off_t)mtdofs) {
			if (seek_result >= 0) errno = EIO;
			goto done;
		}
	}
	ofs = 0;
	if (!last_ino) last_ino = 1;
	if (!target_ino) {
		target_ino = add_dir(dir, 1);
		if (target_ino < 0 || io_error)
			goto done;
	}
	{
		uint32_t source_size;
		if (add_file(filename, target_ino, &source_size) < 0)
			goto done;
		if (mtdtype == MTD_NANDFLASH)
			pad_jffs2(erasesize, source_size);
		else
			pad(erasesize);
	}
	if (io_error) { errno = io_error; goto done; }
	add_data(JFFS2_EOF, sizeof(JFFS2_EOF) - 1);
	pad(erasesize);
	if (io_error) { errno = io_error; goto done; }
	if (mtd_jffs2_trx_fixup_status(trx_fixup, outfd, mtd) < 0)
		goto done;
	err = 0;
done:
	if (io_error) saved_error = io_error;
	else if (err < 0) saved_error = errno ? errno : EIO;
	if (close(outfd) < 0 && err == 0) { err = -1; saved_error = errno ? errno : EIO; }
	if (buf) { free(buf); buf = NULL; }
	outfd = -1;
	if (err < 0) errno = saved_error ? saved_error : EIO;
	return err;
}
