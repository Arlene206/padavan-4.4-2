#define _GNU_SOURCE 1
#define STORAGE_TREE_PERMISSIONS_TEST 1
#include "storage_tree_permissions.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int race_enabled;
static int race_done;
static char race_target[PATH_MAX];
void storage_tree_permissions_test_before_open(int parent_fd, const char *name)
{
	if (!race_enabled || race_done || strcmp(name, "race") != 0)
		return;
	if (renameat(parent_fd, "race", parent_fd, "race-original") != 0)
		return;
	if (symlinkat(race_target, parent_fd, "race") != 0)
		return;
	race_done = 1;
}
static int join_path(char *dst, size_t size, const char *base, const char *leaf)
{
	int n = snprintf(dst, size, "%s/%s", base, leaf);
	return n >= 0 && (size_t)n < size ? 0 : -1;
}
static int write_file(const char *path, mode_t mode)
{
	int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, mode);
	if (fd < 0) return -1;
	if (write(fd, "x", 1) != 1) { close(fd); return -1; }
	return close(fd);
}
static int check_mode(const char *path, mode_t expected)
{
	struct stat st;
	if (stat(path, &st) != 0) return -1;
	if ((st.st_mode & 07777) != expected) { errno = EINVAL; return -1; }
	return 0;
}
static void remove_tree(const char *path)
{
	char command[PATH_MAX + 32];
	if (snprintf(command, sizeof(command), "rm -rf -- '%s'", path) > 0)
		(void)system(command);
}
int main(void)
{
	char temp[]="/tmp/storage-tree-permissions.XXXXXX";
	char root[PATH_MAX], nested[PATH_MAX], file[PATH_MAX];
	char outside[PATH_MAX], outside_file[PATH_MAX], race_root[PATH_MAX], race_dir[PATH_MAX];
	char symlink_file[PATH_MAX], symlink_dir[PATH_MAX], hardlink_file[PATH_MAX], sentinel[PATH_MAX];
	struct storage_tree_permissions_options options;
	struct stat st;
	int root_fd=-1, race_fd=-1, invalid_fd=-1, result=1;
	if (!mkdtemp(temp)) return 1;
	if (join_path(root,sizeof(root),temp,"root") || join_path(nested,sizeof(nested),root,"nested") ||
	    join_path(file,sizeof(file),nested,"file") || join_path(outside,sizeof(outside),temp,"outside") ||
	    join_path(outside_file,sizeof(outside_file),outside,"outside-file") ||
	    join_path(symlink_file,sizeof(symlink_file),root,"file-link") ||
	    join_path(symlink_dir,sizeof(symlink_dir),root,"dir-link") ||
	    join_path(hardlink_file,sizeof(hardlink_file),root,"hardlink") ||
	    join_path(race_root,sizeof(race_root),temp,"race-root") ||
	    join_path(race_dir,sizeof(race_dir),race_root,"race") ||
	    join_path(sentinel,sizeof(sentinel),outside,"sentinel")) goto out;
	if (mkdir(root,0700) || mkdir(nested,0700) || mkdir(outside,0700) ||
	    write_file(file,0600) || write_file(outside_file,0600) || write_file(sentinel,0600) ||
	    symlink(outside_file,symlink_file) || symlink(outside,symlink_dir) ||
	    link(outside_file,hardlink_file)) goto out;
	root_fd=open(root,O_RDONLY|O_DIRECTORY);
	if (root_fd<0) goto out;
	memset(&options,0,sizeof(options)); options.owner=getuid(); options.set_owner=1; options.mode=0777; options.set_mode=1;
	if (storage_tree_permissions_apply(root_fd,&options) || check_mode(root,0777) ||
	    check_mode(nested,0777) || check_mode(file,0777) ||
	    check_mode(outside_file,0600) || check_mode(sentinel,0600)) goto out;
	if (lstat(symlink_file,&st) || !S_ISLNK(st.st_mode) || lstat(symlink_dir,&st) || !S_ISLNK(st.st_mode)) goto out;
	if (mkdir(race_root,0700) || mkdir(race_dir,0700)) goto out;
	race_fd=open(race_root,O_RDONLY|O_DIRECTORY);
	if (race_fd<0 || snprintf(race_target,sizeof(race_target),"%s",outside)>=(int)sizeof(race_target)) goto out;
	race_enabled=1; errno=0;
	if (storage_tree_permissions_apply(race_fd,&options)==0 || !race_done || (errno!=ELOOP && errno!=ENOTDIR)) goto out;
	race_enabled=0;
	if (check_mode(sentinel,0600) || lstat(race_root,&st)) goto out;
	invalid_fd=open(file,O_RDONLY);
	if (invalid_fd<0) goto out;
	errno=0;
	if (storage_tree_permissions_apply(invalid_fd,&options)==0 || errno!=ENOTDIR) goto out;
	puts("storage tree permissions descriptor regression: PASS");
	result=0;
out:
	race_enabled=0;
	if(invalid_fd>=0) close(invalid_fd);
	if(race_fd>=0) close(race_fd);
	if(root_fd>=0) close(root_fd);
	remove_tree(temp);
	return result;
}
