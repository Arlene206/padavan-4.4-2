/* vi: set sw=4 ts=4: */
/*
 * Mini mv implementation for busybox
 *
 * Copyright (C) 2000 by Matt Kraai <kraai@alumni.carnegiemellon.edu>
 * SELinux support by Yuichi Nakamura <ynakam@hitachisoft.jp>
 *
 * Licensed under GPLv2 or later, see file LICENSE in this source tree.
 */

/* Mar 16, 2003      Manuel Novoa III   (mjn3@codepoet.org)
 *
 * Size reduction and improved error checking.
 */

#include "libbb.h"
#include "libcoreutils/coreutils.h"

#if defined(__linux__)
#include <sys/syscall.h>
/* Linux 4.4 MIPS O32 uses syscall base 4000 and renameat2 offset 351. */
#if !defined(__NR_renameat2) && defined(__mips__) && !defined(__mips64)
#define __NR_renameat2 4351
#endif
#ifndef AT_FDCWD
#define AT_FDCWD (-100)
#endif
#ifndef RENAME_NOREPLACE
#define RENAME_NOREPLACE (1U << 0)
#endif
extern long syscall(long int __sysno, ...);
#endif

//usage:#define mv_trivial_usage
//usage:       "[-finT] SOURCE DEST\n"
//usage:       "or: mv [-fin] SOURCE... DIRECTORY"
//usage:#define mv_full_usage "\n\n"
//usage:       "Rename SOURCE to DEST, or move SOURCE(s) to DIRECTORY\n"
//usage:     "\n	-f	Don't prompt before overwriting"
//usage:     "\n	-i	Interactive, prompt before overwrite"
//usage:     "\n	-n	Don't overwrite an existing file"
//usage:     "\n\t-T\tDon't treat DEST as a directory"
//usage:
//usage:#define mv_example_usage
//usage:       "$ mv /tmp/foo /bin/bar\n"

#if ENABLE_FEATURE_MV_LONG_OPTIONS
static const char mv_longopts[] ALIGN1 =
	"interactive\0" No_argument "i"
	"force\0"       No_argument "f"
	"no-clobber\0"  No_argument "n"
	"no-target-directory\0" No_argument "T"
	IF_FEATURE_VERBOSE(
	"verbose\0"     No_argument "v"
	)
	;
#endif

#define OPT_FORCE       (1 << 0)
#define OPT_INTERACTIVE (1 << 1)
#define OPT_NOCLOBBER   (1 << 2)
#define OPT_NO_TARGET_DIR (1 << 4)
#define OPT_VERBOSE     ((1 << 3) * ENABLE_FEATURE_VERBOSE)

/*
 * stat(2) follows symlinks and reports a dangling destination as absent.
 * For -n, recheck that one case with lstat(2), then rely on renameat2's
 * atomic RENAME_NOREPLACE operation to close the check/rename race.
 */
static int mv_stat(const char *path, struct stat *path_stat, unsigned flags)
{
	int status = cp_mv_stat(path, path_stat);

	if (status == 0 && (flags & OPT_NOCLOBBER))
		status = cp_mv_stat2(path, path_stat, lstat);
	return status;
}

static int mv_rename(const char *source, const char *dest, unsigned flags)
{
	if (!(flags & OPT_NOCLOBBER))
		return rename(source, dest);

#if defined(__linux__) && defined(__NR_renameat2)
	return (int)syscall(__NR_renameat2, AT_FDCWD, source,
			    AT_FDCWD, dest, RENAME_NOREPLACE);
#else
	/* Never emulate -n with a racy stat()+rename() sequence. */
	errno = ENOSYS;
	return -1;
#endif
}

int mv_main(int argc, char **argv) MAIN_EXTERNALLY_VISIBLE;
int mv_main(int argc, char **argv)
{
	struct stat dest_stat;
	const char *last;
	const char *dest;
	unsigned flags;
	int dest_exists;
	int status = 0;
	int copy_flag = 0;

#if ENABLE_FEATURE_MV_LONG_OPTIONS
	applet_long_options = mv_longopts;
#endif
	/* Need at least two arguments.
	 * If more than one of -f, -i, -n is specified , only the final one
	 * takes effect (it unsets previous options).
	 */
	opt_complementary = "-2:f-in:i-fn:n-fi";
	flags = getopt32(argv, "finvT");
	argc -= optind;
	argv += optind;
	if ((flags & OPT_NO_TARGET_DIR) && argc != 2)
		bb_show_usage();
	last = argv[argc - 1];

	if (argc == 2) {
		dest_exists = mv_stat(last, &dest_stat, flags);
		if (dest_exists < 0) {
			return EXIT_FAILURE;
		}

		if ((flags & OPT_NO_TARGET_DIR) || !(dest_exists & 2)) { /* last is not a directory */
			dest = last;
			goto DO_MOVE;
		}
	}

	do {
		dest = concat_path_file(last, bb_get_last_path_component_strip(*argv));
		dest_exists = mv_stat(dest, &dest_stat, flags);
		if (dest_exists < 0) {
			goto RET_1;
		}

 DO_MOVE:
		if (dest_exists) {
			if (flags & OPT_NOCLOBBER)
				goto RET_0;
			if (!(flags & OPT_FORCE)
			 && ((access(dest, W_OK) < 0 && isatty(0))
			    || (flags & OPT_INTERACTIVE))
			) {
				if (fprintf(stderr, "mv: overwrite '%s'? ", dest) < 0) {
					goto RET_1;  /* Ouch! fprintf failed! */
				}
				if (!bb_ask_confirmation()) {
					goto RET_0;
				}
			}
		}

		if (mv_rename(*argv, dest, flags) < 0) {
			struct stat source_stat;
			int source_exists;

			if ((flags & OPT_NOCLOBBER) && errno == EEXIST) {
				/* A destination appeared after the preflight check. */
				goto RET_0;
			}
			if ((flags & OPT_NOCLOBBER) && errno == EXDEV) {
				/* The copy fallback cannot provide an atomic no-clobber publish. */
				bb_error_msg("cannot move '%s' to '%s' across filesystems with -n", *argv, dest);
				goto RET_1;
			}
			if (errno != EXDEV
			 || (source_exists = cp_mv_stat2(*argv, &source_stat, lstat)) < 1
			) {
				bb_perror_msg("can't rename '%s'", *argv);
			} else {
				static const char fmt[] ALIGN1 =
					"can't overwrite %sdirectory with %sdirectory";

				if (dest_exists) {
					if (dest_exists == 3) {
						if (source_exists != 3) {
							bb_error_msg(fmt, "", "non-");
							goto RET_1;
						}
					} else {
						if (source_exists == 3) {
							bb_error_msg(fmt, "non-", "");
							goto RET_1;
						}
					}
					if (unlink(dest) < 0) {
						bb_perror_msg("can't remove '%s'", dest);
						goto RET_1;
					}
				}
				/* FILEUTILS_RECUR also prevents nasties like
				 * "read from device and write contents to dst"
				 * instead of "create same device node" */
				copy_flag = FILEUTILS_RECUR | FILEUTILS_PRESERVE_STATUS;
#if ENABLE_SELINUX
				copy_flag |= FILEUTILS_PRESERVE_SECURITY_CONTEXT;
#endif
				if ((copy_file(*argv, dest, copy_flag) >= 0)
				 && (remove_file(*argv, FILEUTILS_RECUR | FILEUTILS_FORCE) >= 0)
				) {
					goto RET_0;
				}
			}
 RET_1:
			status = 1;
		}
 RET_0:
		if (flags & OPT_VERBOSE) {
			printf("'%s' -> '%s'\n", *argv, dest);
		}
		if (dest != last) {
			free((void *) dest);
		}
	} while (*++argv != last);

	return status;
}
