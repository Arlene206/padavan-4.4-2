/* vi: set sw=4 ts=4: */
/* Licensed under GPLv2 or later, see file LICENSE in this source tree.
 *
 * FIXME:
 *    In privileged mode if uname and gname map to a uid and gid then use the
 *    mapped value instead of the uid/gid values in tar header
 *
 * References:
 *    GNU tar and star man pages,
 *    Opengroup's ustar interchange format,
 *    http://www.opengroup.org/onlinepubs/007904975/utilities/pax.html
 */

#include "libbb.h"
#include "bb_archive.h"
#include "tar_size_policy.h"

typedef uint32_t aliased_uint32_t FIX_ALIASING;
typedef off_t    aliased_off_t    FIX_ALIASING;

/* NB: _DESTROYS_ str[len] character! */
static unsigned long long getOctal(const char *str, int len)
{
	unsigned long long v = 0;
	long long signed_value;
	unsigned char marker;
	int first;
	size_t i;

	if (!str || len <= 0)
		bb_error_msg_and_die("invalid tar numeric field");

	marker = (unsigned char)str[0];
	if (!(marker & 0x80)) {
		if (bb_tar_octal_field_to_ull(str, (size_t)len, &v) != 0)
			bb_error_msg_and_die("corrupted octal value in tar header");
		return v;
	}

	/*
	 * GNU tar uses base-256 encoding for large values. The high bit is the
	 * marker and the next bit is the sign; retain signed negative timestamps
	 * while keeping positive uid/gid fields in the full unsigned range.
	 */
	first = bb_tar_base256_first_byte_value(marker);
	if (first < 0) {
		signed_value = (long long)first;
		for (i = 1; i < (size_t)len; i++) {
			if (bb_tar_base256_append_signed_byte(
				    &signed_value, (unsigned char)str[i]) != 0)
				bb_error_msg_and_die("base-256 tar value underflows 64 bits");
		}
		v = (unsigned long long)signed_value;
	} else {
		v = (unsigned long long)first;
		for (i = 1; i < (size_t)len; i++) {
			if (bb_tar_base256_append_unsigned_byte(
				    &v, (unsigned char)str[i]) != 0)
				bb_error_msg_and_die("base-256 tar value overflows 64 bits");
		}
	}
	return v;
}
#define GET_OCTAL(a) getOctal((a), sizeof(a))

/* "global" is 0 or 1 */
static int process_pax_hdr(archive_handle_t *archive_handle, unsigned sz, int global)
{
	char *buf, *p;
	unsigned blk_sz;
	int malformed = 0;
	off_t pending_global_size = archive_handle->tar__pax_global_size;
	smallint pending_global_size_set = archive_handle->tar__pax_global_size_set;
	int global_size_changed = 0;
	int local_size_deletes_global = 0;

	if (!bb_tar_archive_member_size_is_bounded(archive_handle->offset,
						  (off_t)sz, OFF_T_MAX))
		bb_error_msg_and_die("PAX extended header exceeds archive offset range");
	blk_sz = (sz + 511) & (~511);
	p = buf = xmalloc(blk_sz + 1);
	xread(archive_handle->src_fd, buf, blk_sz);
	archive_handle->offset += blk_sz;

	/* prevent bb_strtou from running off the buffer */
	buf[sz] = '\0';

	while (sz != 0) {
		char *end, *value, *equals;
		unsigned long parsed_len;
		unsigned len;
		unsigned prefix_len;
		char *size_value;
		size_t size_length;
		off_t pax_size;

		/* Every record has this format: "LEN NAME=VALUE\n". */
		if (!bb_tar_pax_record_length_starts_with_digit((unsigned char)p[0])) {
			bb_error_msg("malformed extended header, skipped");
			malformed = 1;
			break;
		}
		parsed_len = bb_strtou(p, &end, 10);
		/* expect errno to be EINVAL, because the character
		 * following the digits should be a space
		 * Validate the untrusted record length before advancing p: pointer
		 * arithmetic beyond this bounded header buffer is undefined even if
		 * the following unsigned-underflow check would reject the record.
		 */
		if (!bb_tar_pax_record_length_is_bounded(parsed_len, sz)
		 || errno != EINVAL
		 || *end != ' '
		) {
			bb_error_msg("malformed extended header, skipped");
			malformed = 1;
			// More verbose version:
			//bb_error_msg("malformed extended header at %"OFF_FMT"d, skipped",
			//		archive_handle->offset - (sz + len));
			break;
		}
		/* The bound above proves this conversion fits and is nonzero. */
		len = (unsigned)parsed_len;
		prefix_len = (unsigned)(end + 1 - p);
		if (!bb_tar_pax_record_length_covers_prefix(len, prefix_len)
		 || p[len - 1] != '\n'
		) {
			bb_error_msg("malformed extended header, skipped");
			malformed = 1;
			break;
		}
		equals = memchr(end + 1, '=', len - prefix_len - 1);
		if (!equals || equals == end + 1) {
			bb_error_msg("malformed extended header, skipped");
			malformed = 1;
			break;
		}
		p += len;
		sz -= len;
		/* Replace the validated terminating newline with NUL for xstrdup(). */
		p[-1] = '\0';
		value = end + 1;

		/* POSIX size records apply to this file for x headers and persist
		 * across following files for g headers.
		 */
		if (is_prefixed_with(value, "size=")) {
			size_value = value + sizeof("size=") - 1;
			size_length = (size_t)(p - 1 - size_value);
			if (global) {
				/* Stage global changes so a malformed later record cannot
				 * partially publish this header's persistent attributes.
				 */
				if (size_length == 0) {
					pending_global_size_set = 0;
				} else {
					if (bb_tar_pax_size_to_off_t(size_value, size_length,
								     OFF_T_MAX, &pax_size) != 0)
						bb_error_msg_and_die("invalid global PAX size attribute");
					pending_global_size = pax_size;
					pending_global_size_set = 1;
				}
				global_size_changed = 1;
			} else if (size_length == 0) {
				/* A null local value deletes the prior global value too. */
				archive_handle->tar__pax_size_set = 0;
				local_size_deletes_global = 1;
			} else {
				if (bb_tar_pax_size_to_off_t(size_value, size_length,
							     OFF_T_MAX, &pax_size) != 0)
					bb_error_msg_and_die("invalid per-file PAX size attribute");
				archive_handle->tar__pax_size = pax_size;
				archive_handle->tar__pax_size_set = 1;
				local_size_deletes_global = 0;
			}
			continue;
		}

		/* This tar reader has no persistent global path/linkpath state. Applying
		 * such records inconsistently would make later member names or link
		 * targets depend on archive-global overrides that are not tracked here.
		 * Reject them before any following member can be extracted.
		 */
		if (global && is_prefixed_with(value, "path="))
			bb_error_msg_and_die("unsupported global PAX path attribute");
		if (global && is_prefixed_with(value, "linkpath="))
			bb_error_msg_and_die("unsupported global PAX linkpath attribute");

#if ENABLE_FEATURE_TAR_GNU_EXTENSIONS
		if (!global && is_prefixed_with(value, "path=")) {
			value += sizeof("path=") - 1;
			if (memchr(value, '\0', (size_t)(p - 1 - value)))
				bb_error_msg_and_die("NUL byte in per-file PAX path attribute");
			free(archive_handle->tar__longname);
			/* An empty PAX value deletes a prior GNU/PAX name override. */
			archive_handle->tar__longname = value[0] ? xstrdup(value) : NULL;
			continue;
		}

		/* POSIX per-file linkpath overrides the ustar linkname field. Keep it
		 * in the same pending slot as GNU K so the final effective target is
		 * validated by the extractor after all extension headers are parsed.
		 */
		if (!global && is_prefixed_with(value, "linkpath=")) {
			value += sizeof("linkpath=") - 1;
			if (memchr(value, '\0', (size_t)(p - 1 - value)))
				bb_error_msg_and_die("NUL byte in per-file PAX linkpath attribute");
			free(archive_handle->tar__linkname);
			/* An empty PAX value deletes a prior GNU/PAX link override. */
			archive_handle->tar__linkname = value[0] ? xstrdup(value) : NULL;
			continue;
		}
#endif

#if ENABLE_FEATURE_TAR_SELINUX
		/* Scan for SELinux contexts, via "RHT.security.selinux" keyword.
		 * This is what Red Hat's patched version of tar uses.
		 */
# define SELINUX_CONTEXT_KEYWORD "RHT.security.selinux"
		if (is_prefixed_with(value, SELINUX_CONTEXT_KEYWORD"=")) {
			value += sizeof(SELINUX_CONTEXT_KEYWORD"=") - 1;
			if (memchr(value, '\0', (size_t)(p - 1 - value)))
				bb_error_msg_and_die("NUL byte in PAX SELinux context attribute");
			free(archive_handle->tar__sctx[global]);
			archive_handle->tar__sctx[global] = xstrdup(value);
			continue;
		}
#endif
	}

	free(buf);
	/*
	 * Commit global-header updates only after the entire header is valid.
	 * A valid empty local value also removes the corresponding global value;
	 * a malformed local header must not partially mutate persistent state.
	 */
	if (!malformed) {
		if (global && global_size_changed) {
			archive_handle->tar__pax_global_size = pending_global_size;
			archive_handle->tar__pax_global_size_set = pending_global_size_set;
		} else if (!global && local_size_deletes_global) {
			archive_handle->tar__pax_global_size_set = 0;
		}
	}
	return malformed ? -1 : 0;
}

char FAST_FUNC get_header_tar(archive_handle_t *archive_handle)
{
	file_header_t *file_header = archive_handle->file_header;
	struct tar_header_t tar;
	char *cp;
	int i, sum_u, sum;
#if ENABLE_FEATURE_TAR_OLDSUN_COMPATIBILITY
	int sum_s;
#endif
	int parse_names;
	int is_link;

	/* Our "private data" */
#if ENABLE_FEATURE_TAR_GNU_EXTENSIONS
# define p_longname (archive_handle->tar__longname)
# define p_linkname (archive_handle->tar__linkname)
#else
# define p_longname 0
# define p_linkname 0
#endif

#if ENABLE_FEATURE_TAR_GNU_EXTENSIONS || ENABLE_FEATURE_TAR_SELINUX
 again:
#endif
	/* Align header */
	data_align(archive_handle, 512);

 again_after_align:

#if ENABLE_DESKTOP || ENABLE_FEATURE_TAR_AUTODETECT
	/* to prevent misdetection of bz2 sig */
	*(aliased_uint32_t*)&tar = 0;
	i = full_read(archive_handle->src_fd, &tar, 512);
	/* If GNU tar sees EOF in above read, it says:
	 * "tar: A lone zero block at N", where N = kilobyte
	 * where EOF was met (not EOF block, actual EOF!),
	 * and exits with EXIT_SUCCESS.
	 * We will mimic exit(EXIT_SUCCESS), although we will not mimic
	 * the message and we don't check whether we indeed
	 * saw zero block directly before this. */
	if (i == 0) {
		bb_error_msg("short read");
		/* this merely signals end of archive, not exit(1): */
		return EXIT_FAILURE;
	}
	if (i != 512) {
		IF_FEATURE_TAR_AUTODETECT(goto autodetect;)
		bb_error_msg_and_die("short read");
	}

#else
	i = 512;
	xread(archive_handle->src_fd, &tar, i);
#endif
	if (!bb_tar_archive_member_size_is_bounded(archive_handle->offset,
						  (off_t)i, OFF_T_MAX))
		bb_error_msg_and_die("tar header exceeds archive offset range");
	archive_handle->offset += i;

	/* If there is no filename its an empty header */
	if (tar.name[0] == 0 && tar.prefix[0] == 0) {
		if (archive_handle->tar__end) {
			/* Second consecutive empty header - end of archive.
			 * Read until the end to empty the pipe from gz or bz2
			 */
			while (full_read(archive_handle->src_fd, &tar, 512) == 512)
				continue;
			return EXIT_FAILURE; /* "end of archive" */
		}
		archive_handle->tar__end = 1;
		return EXIT_SUCCESS; /* "decoded one header" */
	}
	archive_handle->tar__end = 0;

	/* Check header has valid magic, "ustar" is for the proper tar,
	 * five NULs are for the old tar format  */
	if (!is_prefixed_with(tar.magic, "ustar")
	 && (!ENABLE_FEATURE_TAR_OLDGNU_COMPATIBILITY
	     || memcmp(tar.magic, "\0\0\0\0", 5) != 0)
	) {
#if ENABLE_FEATURE_TAR_AUTODETECT
 autodetect:
		/* Two different causes for lseek() != 0:
		 * unseekable fd (would like to support that too, but...),
		 * or not first block (false positive, it's not .gz/.bz2!) */
		if (lseek(archive_handle->src_fd, -i, SEEK_CUR) != 0)
			goto err;
		if (setup_unzip_on_fd(archive_handle->src_fd, /*fail_if_not_compressed:*/ 0) != 0)
 err:
			bb_error_msg_and_die("invalid tar magic");
		archive_handle->offset = 0;
		goto again_after_align;
#endif
		bb_error_msg_and_die("invalid tar magic");
	}

	/* Do checksum on headers.
	 * POSIX says that checksum is done on unsigned bytes, but
	 * Sun and HP-UX gets it wrong... more details in
	 * GNU tar source. */
#if ENABLE_FEATURE_TAR_OLDSUN_COMPATIBILITY
	sum_s = ' ' * sizeof(tar.chksum);
#endif
	sum_u = ' ' * sizeof(tar.chksum);
	for (i = 0; i < 148; i++) {
		sum_u += ((unsigned char*)&tar)[i];
#if ENABLE_FEATURE_TAR_OLDSUN_COMPATIBILITY
		sum_s += ((signed char*)&tar)[i];
#endif
	}
	for (i = 156; i < 512; i++) {
		sum_u += ((unsigned char*)&tar)[i];
#if ENABLE_FEATURE_TAR_OLDSUN_COMPATIBILITY
		sum_s += ((signed char*)&tar)[i];
#endif
	}
	/* Checksum is also a fixed-width octal field; do not let libc stop
	 * parsing at a NUL and silently ignore bytes later in the field.
	 */
	{
		unsigned long long checksum_value;

		/* Eight octal digits fit in unsigned long on supported targets. */
		if (bb_tar_octal_field_to_ull(tar.chksum, sizeof(tar.chksum),
					      &checksum_value) != 0) {
			bb_error_msg_and_die("invalid tar header checksum");
		}
		sum = (unsigned long)checksum_value;
	}
	if (sum_u != sum IF_FEATURE_TAR_OLDSUN_COMPATIBILITY(&& sum_s != sum)) {
		bb_error_msg_and_die("invalid tar header checksum");
	}

	/* 0 is reserved for high perf file, treat as normal file */
	if (!tar.typeflag) tar.typeflag = '0';
	parse_names = (tar.typeflag >= '0' && tar.typeflag <= '7');

	/* Fixed-width numeric parsing leaves all neighboring header fields intact. */
	if (tar.typeflag == '3' || tar.typeflag == '4') {
		unsigned long long minor_value = GET_OCTAL(tar.devminor);
		unsigned long long major_value = GET_OCTAL(tar.devmajor);
		unsigned int minor, major;

		if (bb_tar_device_component_to_uint(minor_value, &minor) != 0
		 || bb_tar_device_component_to_uint(major_value, &major) != 0)
			bb_error_msg_and_die("tar device number exceeds supported range");
		file_header->device = makedev(major, minor);
	}
	is_link = (tar.typeflag == '1' || tar.typeflag == '2');
	file_header->link_target = NULL;
	if (!p_linkname && is_link && parse_names && tar.linkname[0]) {
		file_header->link_target = xstrndup(tar.linkname, sizeof(tar.linkname));
	}
#if ENABLE_FEATURE_TAR_UNAME_GNAME
	file_header->tar__uname = tar.uname[0] ? xstrndup(tar.uname, sizeof(tar.uname)) : NULL;
	file_header->tar__gname = tar.gname[0] ? xstrndup(tar.gname, sizeof(tar.gname)) : NULL;
#endif
	{
		unsigned long long mtime_value = GET_OCTAL(tar.mtime);

		if (bb_tar_mtime_value_to_time_t(mtime_value, &file_header->mtime) != 0)
			bb_error_msg_and_die("tar modification time exceeds supported range");
	}
	if (bb_tar_size_to_off_t(GET_OCTAL(tar.size), OFF_T_MAX,
					 &file_header->size) != 0)
		bb_error_msg_and_die("invalid tar file size");
	{
		unsigned long long gid_value = GET_OCTAL(tar.gid);

		if (bb_tar_gid_value_to_gid_t(gid_value, &file_header->gid) != 0)
			bb_error_msg_and_die("tar group ID exceeds supported range");
	}
	{
		unsigned long long uid_value = GET_OCTAL(tar.uid);

		if (bb_tar_uid_value_to_uid_t(uid_value, &file_header->uid) != 0)
			bb_error_msg_and_die("tar user ID exceeds supported range");
	}
	/* Set bits 0-11 of the files mode */
	file_header->mode = 07777 & GET_OCTAL(tar.mode);

	file_header->name = NULL;
	if (!p_longname && parse_names) {
		/* we trash mode[0] here, it's ok */
		//tar.name[sizeof(tar.name)] = '\0'; - gcc 4.3.0 would complain
		tar.mode[0] = '\0';
		if (tar.prefix[0]) {
			/* and padding[0] */
			//tar.prefix[sizeof(tar.prefix)] = '\0'; - gcc 4.3.0 would complain
			tar.padding[0] = '\0';
			file_header->name = concat_path_file(tar.prefix, tar.name);
		} else
			file_header->name = xstrdup(tar.name);
	}

	/* Set bits 12-15 of the files mode */
	/* (typeflag was not trashed because chksum does not use getOctal) */
	switch (tar.typeflag) {
	case '1': /* hardlink */
		/* we mark hardlinks as regular files with zero size and a link name */
		file_header->mode |= S_IFREG;
		/* on size of link fields from star(4)
		 * ... For tar archives written by pre POSIX.1-1988
		 * implementations, the size field usually contains the size of
		 * the file and needs to be ignored as no data may follow this
		 * header type.  For POSIX.1- 1988 compliant archives, the size
		 * field needs to be 0.  For POSIX.1-2001 compliant archives,
		 * the size field may be non zero, indicating that file data is
		 * included in the archive.
		 * i.e; always assume this is zero for safety.
		 */
		goto size0;
	case '7':
	/* case 0: */
	case '0':
#if ENABLE_FEATURE_TAR_OLDGNU_COMPATIBILITY
		if (last_char_is(file_header->name, '/')) {
			goto set_dir;
		}
#endif
		file_header->mode |= S_IFREG;
		break;
	case '2':
		file_header->mode |= S_IFLNK;
		/* have seen tarballs with size field containing
		 * the size of the link target's name */
 size0:
		file_header->size = 0;
		break;
	case '3':
		file_header->mode |= S_IFCHR;
		goto size0; /* paranoia */
	case '4':
		file_header->mode |= S_IFBLK;
		goto size0;
	case '5':
 IF_FEATURE_TAR_OLDGNU_COMPATIBILITY(set_dir:)
		file_header->mode |= S_IFDIR;
		goto size0;
	case '6':
		file_header->mode |= S_IFIFO;
		goto size0;
	case 'g':	/* pax global header */
	case 'x': {	/* pax extended header */
		if (!bb_tar_extended_header_size_is_bounded(file_header->size)) { /* paranoia */
			archive_handle->tar__pax_size_set = 0;
#if ENABLE_FEATURE_TAR_GNU_EXTENSIONS
			/* An invalid PAX header breaks the pending GNU L/K sequence. */
			free(p_longname);
			p_longname = NULL;
			free(p_linkname);
			p_linkname = NULL;
#endif
			goto skip_ext_hdr;
		}
		if (process_pax_hdr(archive_handle, file_header->size, (tar.typeflag == 'g')) != 0) {
			archive_handle->tar__pax_size_set = 0;
#if ENABLE_FEATURE_TAR_GNU_EXTENSIONS
			/* A malformed PAX record also terminates pending GNU L/K metadata. */
			free(p_longname);
			p_longname = NULL;
			free(p_linkname);
			p_linkname = NULL;
#endif
#if ENABLE_FEATURE_TAR_SELINUX
			/* Discard partial SELinux state from the rejected PAX header too. */
			free(archive_handle->tar__sctx[
				tar.typeflag == 'g' ? PAX_GLOBAL : PAX_NEXT_FILE]);
			archive_handle->tar__sctx[
				tar.typeflag == 'g' ? PAX_GLOBAL : PAX_NEXT_FILE] = NULL;
#endif
		}
		goto again_after_align;
#if ENABLE_FEATURE_TAR_GNU_EXTENSIONS
/* See http://www.gnu.org/software/tar/manual/html_node/Extensions.html */
	case 'L':
		if (!bb_tar_extended_header_size_is_bounded(file_header->size)) {
			/* Discard stale metadata rather than applying it to a later member. */
			free(p_longname);
			p_longname = NULL;
			goto skip_ext_hdr;
		}
		if (!bb_tar_archive_member_size_is_bounded(archive_handle->offset,
						  file_header->size, OFF_T_MAX))
			bb_error_msg_and_die("GNU long-name payload exceeds archive offset range");
		/* free: paranoia: tar with several consecutive longnames */
		free(p_longname);
		/* For paranoia reasons we allocate extra NUL char */
		p_longname = xzalloc(file_header->size + 1);
		/* We read ASCIZ string, including NUL */
		xread(archive_handle->src_fd, p_longname, file_header->size);
		archive_handle->offset += file_header->size;
		/* return get_header_tar(archive_handle); */
		/* gcc 4.1.1 didn't optimize it into jump */
		/* so we will do it ourself, this also saves stack */
		goto again;
	case 'K':
		if (!bb_tar_extended_header_size_is_bounded(file_header->size)) {
			/* Discard stale metadata rather than applying it to a later member. */
			free(p_linkname);
			p_linkname = NULL;
			goto skip_ext_hdr;
		}
		if (!bb_tar_archive_member_size_is_bounded(archive_handle->offset,
						  file_header->size, OFF_T_MAX))
			bb_error_msg_and_die("GNU long-link payload exceeds archive offset range");
		free(p_linkname);
		p_linkname = xzalloc(file_header->size + 1);
		xread(archive_handle->src_fd, p_linkname, file_header->size);
		archive_handle->offset += file_header->size;
		/* return get_header_tar(archive_handle); */
		goto again;
/*
 *	case 'S':	// Sparse file
 * Was seen in the wild. Not supported (yet?).
 * See https://www.gnu.org/software/tar/manual/html_section/tar_92.html
 * for the format. (An "Old GNU Format" was seen, not PAX formats).
 */
//	case 'D':	/* GNU dump dir */
//	case 'M':	/* Continuation of multi volume archive */
//	case 'N':	/* Old GNU for names > 100 characters */
//	case 'V':	/* Volume header */
#endif
	}
 skip_ext_hdr:
	{
		unsigned long long blocks;
		bb_error_msg("warning: skipping header '%c'", tar.typeflag);
		/* Round in an unsigned, wider type: size may be near OFF_T_MAX. */
		blocks = ((unsigned long long)file_header->size + 511ULL) / 512ULL;
		while (blocks--) {
			xread(archive_handle->src_fd, &tar, 512);
			archive_handle->offset = bb_tar_archive_offset_advance_tar_block(
				archive_handle->offset, OFF_T_MAX);
		}
		/* return get_header_tar(archive_handle); */
		goto again_after_align;
	}
	default:
		bb_error_msg_and_die("unknown typeflag: 0x%x", tar.typeflag);
	}

	/*
	 * A local x-header size overrides the persistent global g-header size.
	 * A valid empty local value has already removed the global value.
	 */
	if (archive_handle->tar__pax_size_set
	 || archive_handle->tar__pax_global_size_set
	) {
		off_t pax_size = archive_handle->tar__pax_size_set
			? archive_handle->tar__pax_size
			: archive_handle->tar__pax_global_size;
		if (tar.typeflag == '0' || tar.typeflag == '7') {
			if (S_ISREG(file_header->mode))
				file_header->size = pax_size;
			else if (pax_size != 0)
				bb_error_msg_and_die("nonzero PAX size for non-regular member");
		} else if (pax_size != 0) {
			bb_error_msg_and_die("nonzero PAX size for non-regular member");
		}
	}
	archive_handle->tar__pax_size_set = 0;

#if ENABLE_FEATURE_TAR_GNU_EXTENSIONS
	if (p_longname) {
		file_header->name = p_longname;
		p_longname = NULL;
	}
	if (p_linkname) {
		if (is_link)
			file_header->link_target = p_linkname;
		else
			free(p_linkname);
		p_linkname = NULL;
	}
#endif

	/* Hardlink validation is independent of optional GNU/SELinux metadata support. */
	if (tar.typeflag == '1' &&
	    (!file_header->link_target || !file_header->link_target[0]))
		bb_error_msg_and_die("empty hard link target");

	/* Everything up to and including last ".." component is stripped */
	overlapping_strcpy(file_header->name, strip_unsafe_prefix(file_header->name));

	/* Strip trailing '/' in directories */
	/* Must be done after mode is set as '/' is used to check if it's a directory */
	cp = last_char_is(file_header->name, '/');

	if (!bb_tar_archive_member_size_is_bounded(archive_handle->offset,
						  file_header->size, OFF_T_MAX))
		bb_error_msg_and_die("tar member data exceeds archive offset range");

	if (archive_handle->filter(archive_handle) == EXIT_SUCCESS) {
		archive_handle->action_header(/*archive_handle->*/ file_header);
		/* Note that we kill the '/' only after action_header() */
		/* (like GNU tar 1.15.1: verbose mode outputs "dir/dir/") */
		if (cp)
			*cp = '\0';
		archive_handle->action_data(archive_handle);
		if (archive_handle->accept || archive_handle->reject
		 || (archive_handle->ah_flags & ARCHIVE_REMEMBER_NAMES)
		) {
			llist_add_to(&archive_handle->passed, file_header->name);
		} else /* Caller isn't interested in list of unpacked files */
			free(file_header->name);
	} else {
		data_skip(archive_handle);
		free(file_header->name);
	}
	archive_handle->offset += file_header->size;

	free(file_header->link_target);
	/* Do not free(file_header->name)!
	 * It might be inserted in archive_handle->passed - see above */
#if ENABLE_FEATURE_TAR_UNAME_GNAME
	free(file_header->tar__uname);
	free(file_header->tar__gname);
#endif
	return EXIT_SUCCESS; /* "decoded one header" */
}
