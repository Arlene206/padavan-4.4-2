#include <assert.h>
#include <errno.h>
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static unsigned int open_eintr_remaining, open_eintr_seen;
static unsigned int mkstemp_eintr_remaining, mkstemp_eintr_seen;
static int mkstemp_verify_template, mkstemp_template_captured;
static char mkstemp_original_template[512];
static unsigned int fchmod_eintr_remaining, fchmod_eintr_seen;
static int fchmod_fail_errno;
static int open_fail_errno;
static unsigned int read_eintr_remaining, read_eintr_seen;
static unsigned int write_eintr_remaining, write_eintr_seen;
static int read_fail_errno, fail_unlink_count;
static unsigned int unlink_eintr_remaining, unlink_calls;
static int test_unlink_once(const char *path);

static int
test_hook_mkstemp(char *path)
{
    size_t length;

    if (mkstemp_verify_template) {
        if (!mkstemp_template_captured) {
            length = strlen(path);
            assert(length < sizeof(mkstemp_original_template));
            memcpy(mkstemp_original_template, path, length + 1);
            mkstemp_template_captured = 1;
        } else {
            assert(strcmp(path, mkstemp_original_template) == 0);
        }
    }
    if (mkstemp_eintr_remaining) {
        --mkstemp_eintr_remaining;
        ++mkstemp_eintr_seen;
        length = strlen(path);
        assert(length >= 6);
        /* Simulate a failed implementation that dirties the mutable template. */
        path[length - 1] = 'Z';
        errno = EINTR;
        return -1;
    }
    if (mkstemp_verify_template)
        assert(strcmp(path, mkstemp_original_template) == 0);
    return mkstemp(path);
}

static int
test_hook_fchmod(int fd, mode_t mode)
{
    ++fchmod_eintr_seen;
    if (fchmod_eintr_remaining) {
        --fchmod_eintr_remaining;
        errno = EINTR;
        return -1;
    }
    if (fchmod_fail_errno) {
        errno = fchmod_fail_errno;
        return -1;
    }
    return fchmod(fd, mode);
}

static int
test_hook_open(const char *path, int flags, void *context)
{
    (void)context;
    if (open_eintr_remaining) {
        --open_eintr_remaining;
        ++open_eintr_seen;
        errno = EINTR;
        return -1;
    }
    if (open_fail_errno) {
        int error_number = open_fail_errno;
        open_fail_errno = 0;
        errno = error_number;
        return -1;
    }
    return open(path, flags);
}

static ssize_t
test_hook_read(int fd, void *buffer, size_t size)
{
    if (read_eintr_remaining) {
        --read_eintr_remaining;
        ++read_eintr_seen;
        errno = EINTR;
        return -1;
    }
    if (read_fail_errno) {
        int error_number = read_fail_errno;
        read_fail_errno = 0;
        errno = error_number;
        return -1;
    }
    return read(fd, buffer, size);
}

static ssize_t
test_hook_write(int fd, const void *buffer, size_t size)
{
    if (write_eintr_remaining) {
        --write_eintr_remaining;
        ++write_eintr_seen;
        errno = EINTR;
        return -1;
    }
    return write(fd, buffer, size);
}

#define FIREWALL_HOOK_FILE_OPEN test_hook_open
#define FIREWALL_HOOK_FILE_MKSTEMP test_hook_mkstemp
#define FIREWALL_HOOK_FILE_FCHMOD test_hook_fchmod
#define FIREWALL_HOOK_FILE_READ test_hook_read
#define FIREWALL_HOOK_FILE_WRITE test_hook_write
#define FIREWALL_HOOK_FILE_UNLINK test_unlink_once
#include "../firewall_hook_file.h"
static void write_text(const char *p,const char *v){FILE *f=fopen(p,"w");assert(f);assert(fputs(v,f)>=0);assert(fclose(f)==0);}


static int
test_unlink_once(const char *path)
{
	++unlink_calls;
	if (unlink_eintr_remaining > 0) {
		--unlink_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	if (fail_unlink_count > 0) {
		--fail_unlink_count;
		errno = EACCES;
		return -1;
	}
	return unlink(path);
}

typedef struct {
    unsigned int failures;
    unsigned int calls;
} registry_remove_context_t;

static int
test_registry_remove(char *path, void *context)
{
    registry_remove_context_t *state = (registry_remove_context_t *)context;

    ++state->calls;
    if (state->failures) {
        --state->failures;
        errno = EACCES;
        return -1;
    }
    path[0] = '\0';
    return 0;
}

static void
test_hook_cleanup_registry_retries_and_retains_paths(void)
{
    firewall_hook_cleanup_registry_t registry;
    registry_remove_context_t state;
    unsigned int i;
    char path[64];

    memset(&registry, 0, sizeof(registry));
    memset(&state, 0, sizeof(state));
    assert(firewall_hook_cleanup_registry_track(
        &registry, "/home/root/.post-firewall-ABC123") == 0);
    assert(firewall_hook_cleanup_registry_track(
        &registry, "/home/root/.post-firewall-ABC123") == 0);
    assert(registry.count == 1 && !registry.untracked);

    state.failures = 1;
    errno = 0;
    assert(firewall_hook_cleanup_registry_retry(
        &registry, test_registry_remove, &state) == -1);
    assert(errno == EACCES && state.calls == 1);
    assert(registry.count == 1);
    assert(strcmp(registry.paths[0], "/home/root/.post-firewall-ABC123") == 0);

    assert(firewall_hook_cleanup_registry_retry(
        &registry, test_registry_remove, &state) == 0);
    assert(state.calls == 2 && registry.count == 0);

    memset(&registry, 0, sizeof(registry));
    errno = 0;
    assert(firewall_hook_cleanup_registry_track(
        &registry, "/tmp/not-a-hook") == -1);
    assert(errno == EINVAL && registry.untracked);
    errno = 0;
    assert(firewall_hook_cleanup_registry_retry(
        &registry, test_registry_remove, &state) == -1);
    assert(errno == EBUSY);

    memset(&registry, 0, sizeof(registry));
    for (i = 0; i < FIREWALL_HOOK_CLEANUP_MAX_PENDING; ++i) {
        assert(snprintf(path, sizeof(path), "/home/root/.hook-%u", i) > 0);
        assert(firewall_hook_cleanup_registry_track(&registry, path) == 0);
    }
    assert(registry.count == FIREWALL_HOOK_CLEANUP_MAX_PENDING);
    assert(firewall_hook_cleanup_registry_track(
        &registry, "/home/root/.hook-overflow") == -1);
    assert(errno == ENOSPC && registry.untracked);
}
static unsigned int
test_directory_entry_count(const char *path)
{
 DIR *dir = opendir(path);
 struct dirent *entry;
 unsigned int count = 0;
 assert(dir);
 while ((entry = readdir(dir)) != NULL)
  if (strcmp(entry->d_name, ".") && strcmp(entry->d_name, ".."))
   ++count;
 assert(closedir(dir) == 0);
 return count;
}

static void
test_bounded_io_retries(const char *src, const char *dir,
                        char *staged, size_t staged_size)
{
 open_eintr_remaining = RC_IO_MAX_EINTR_RETRIES;
 read_eintr_remaining = RC_IO_MAX_EINTR_RETRIES;
 write_eintr_remaining = RC_IO_MAX_EINTR_RETRIES;
 open_eintr_seen = read_eintr_seen = write_eintr_seen = 0;
 assert(firewall_hook_file_stage(src,dir,".hook-",staged,staged_size) == 0);
 assert(open_eintr_seen == RC_IO_MAX_EINTR_RETRIES);
 assert(read_eintr_seen == RC_IO_MAX_EINTR_RETRIES);
 assert(write_eintr_seen == RC_IO_MAX_EINTR_RETRIES);
 unlink_eintr_remaining = 2;
 unlink_calls = 0;
 assert(firewall_hook_file_remove(staged) == 0);
 assert(unlink_calls == 3);

 assert(firewall_hook_file_stage(src,dir,".hook-bound-",staged,staged_size) == 0);
 unlink_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
 unlink_calls = 0;
 errno = 0;
 assert(firewall_hook_file_remove(staged) == -1);
 assert(errno == EINTR && unlink_calls == RC_IO_MAX_EINTR_RETRIES + 1U);
 assert(staged[0] != '\0' && access(staged,F_OK) == 0);
 unlink_eintr_remaining = 0;
 assert(firewall_hook_file_remove(staged) == 0);

 open_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
 open_eintr_seen = 0;
 errno = 0;
 assert(firewall_hook_file_stage(src,dir,".hook-",staged,staged_size) == -1);
 assert(errno == EINTR && open_eintr_seen == RC_IO_MAX_EINTR_RETRIES + 1U);
 assert(staged[0] == '\0' && test_directory_entry_count(dir) == 0);

 open_eintr_remaining = 0;
 open_eintr_seen = 0;
 open_fail_errno = EACCES;
 errno = 0;
 assert(firewall_hook_file_stage(src,dir,".hook-",staged,staged_size) == -1);
 assert(errno == EACCES && open_eintr_seen == 0 && open_fail_errno == 0);
 assert(staged[0] == '\0' && test_directory_entry_count(dir) == 0);


 read_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
 write_eintr_remaining = 0;
 read_eintr_seen = write_eintr_seen = 0;
 errno = 0;
 assert(firewall_hook_file_stage(src,dir,".hook-",staged,staged_size) == -1);
 assert(errno == EINTR && read_eintr_seen == RC_IO_MAX_EINTR_RETRIES + 1U);
 assert(staged[0] == '\0' && test_directory_entry_count(dir) == 0);

 read_fail_errno = EIO;
 unlink_eintr_remaining = 2;
 unlink_calls = 0;
 errno = 0;
 assert(firewall_hook_file_stage(src,dir,".hook-fail-",staged,staged_size) == -1);
 assert(errno == EIO);
 assert(staged[0] == '\0' && unlink_calls == 3);
 assert(test_directory_entry_count(dir) == 0);

 read_fail_errno = EIO;
 fail_unlink_count = 1;
 unlink_calls = 0;
 errno = 0;
 assert(firewall_hook_file_stage(src,dir,".hook-retained-",staged,staged_size) == -1);
 assert(errno == EIO);
 assert(staged[0] != '\0' && access(staged,F_OK) == 0);
 assert(unlink_calls == 1);
 assert(firewall_hook_file_remove(staged) == 0);
 assert(staged[0] == '\0' && test_directory_entry_count(dir) == 0);
 read_eintr_remaining = 0;
 write_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
 read_eintr_seen = write_eintr_seen = 0;
 errno = 0;
 assert(firewall_hook_file_stage(src,dir,".hook-",staged,staged_size) == -1);
 assert(errno == EINTR && write_eintr_seen == RC_IO_MAX_EINTR_RETRIES + 1U);
 assert(staged[0] == '\0' && test_directory_entry_count(dir) == 0);

 read_eintr_remaining = write_eintr_remaining = 0;
 read_eintr_seen = write_eintr_seen = 0;

 fchmod_eintr_remaining = RC_IO_MAX_EINTR_RETRIES;
 fchmod_eintr_seen = 0;
 fchmod_fail_errno = 0;
 assert(firewall_hook_file_stage(src,dir,".hook-fchmod-retry-",staged,staged_size) == 0);
 assert(fchmod_eintr_seen == RC_IO_MAX_EINTR_RETRIES + 1U);
 assert(firewall_hook_file_remove(staged) == 0);

 fchmod_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
 fchmod_eintr_seen = 0;
 errno = 0;
 assert(firewall_hook_file_stage(src,dir,".hook-fchmod-exhaust-",staged,staged_size) == -1);
 assert(errno == EINTR && fchmod_eintr_seen == RC_IO_MAX_EINTR_RETRIES + 1U);
 assert(staged[0] == '\0' && test_directory_entry_count(dir) == 0);
 fchmod_eintr_remaining = 0;

 fchmod_eintr_seen = 0;
 fchmod_fail_errno = EACCES;
 errno = 0;
 assert(firewall_hook_file_stage(src,dir,".hook-fchmod-error-",staged,staged_size) == -1);
 assert(errno == EACCES && fchmod_eintr_seen == 1);
 assert(staged[0] == '\0' && test_directory_entry_count(dir) == 0);
 fchmod_fail_errno = 0;

 mkstemp_eintr_remaining = RC_IO_MAX_EINTR_RETRIES;
 mkstemp_eintr_seen = 0;
 mkstemp_template_captured = 0;
 mkstemp_verify_template = 1;
 assert(firewall_hook_file_stage(src,dir,".hook-mkstemp-retry-",staged,staged_size) == 0);
 assert(mkstemp_eintr_seen == RC_IO_MAX_EINTR_RETRIES);
 mkstemp_verify_template = 0;
 assert(firewall_hook_file_remove(staged) == 0);

 mkstemp_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
 mkstemp_eintr_seen = 0;
 mkstemp_template_captured = 0;
 mkstemp_verify_template = 1;
 errno = 0;
 assert(firewall_hook_file_stage(src,dir,".hook-mkstemp-exhaust-",staged,staged_size) == -1);
 assert(errno == EINTR);
 assert(mkstemp_eintr_seen == RC_IO_MAX_EINTR_RETRIES + 1U);
 mkstemp_verify_template = 0;
 mkstemp_eintr_remaining = 0;
 assert(staged[0] == '\0' && test_directory_entry_count(dir) == 0);
}

int main(void){
 char root[]="/tmp/firewall-hook-file-test.XXXXXX",dir[256],src[256],linkp[256],hard[256],fifo[256],sentinel[256],staged[512],buf[128];
 FILE *fp;struct stat st;int fd;
 assert(mkdtemp(root));
 test_hook_cleanup_registry_retries_and_retains_paths();
 assert(snprintf(dir,sizeof(dir),"%s/private",root)>0);assert(mkdir(dir,0700)==0);
 assert(snprintf(src,sizeof(src),"%s/source.sh",root)>0);
 assert(snprintf(linkp,sizeof(linkp),"%s/source-link.sh",root)>0);
 assert(snprintf(hard,sizeof(hard),"%s/source-hardlink.sh",root)>0);
 assert(snprintf(fifo,sizeof(fifo),"%s/source.fifo",root)>0);
 assert(snprintf(sentinel,sizeof(sentinel),"%s/sentinel",root)>0);
 write_text(src,"#!/bin/sh\nprintf 'trusted hook\\n'\n");write_text(sentinel,"preserve-me\n");assert(chmod(src,0644)==0);
 test_bounded_io_retries(src,dir,staged,sizeof(staged));
 assert(firewall_hook_file_stage(src,dir,".hook-",staged,sizeof(staged))==0);
 assert(stat(staged,&st)==0&&S_ISREG(st.st_mode));assert(st.st_uid==geteuid()&&(st.st_mode&0777)==0600);assert(strcmp(staged,src));
 fp=fopen(staged,"r");assert(fp&&fgets(buf,sizeof(buf),fp));assert(strcmp(buf,"#!/bin/sh\n")==0);assert(fclose(fp)==0);
 {
 char retained[512];
 assert(snprintf(retained,sizeof(retained),"%s",staged)>0);
 fail_unlink_count=1;
 assert(firewall_hook_file_remove_with(staged,test_unlink_once)==-1);
 assert(errno==EACCES&&staged[0]!='\0'&&access(retained,F_OK)==0);
 assert(firewall_hook_file_remove_with(staged,test_unlink_once)==0);
 assert(staged[0]=='\0'&&access(retained,F_OK)!=0&&errno==ENOENT);
}

 assert(chmod(src,0755)==0);assert(firewall_hook_file_stage(src,dir,".hook-",staged,sizeof(staged))==0);
 assert(stat(staged,&st)==0&&(st.st_mode&0777)==0700);assert(firewall_hook_file_remove(staged)==0);assert(chmod(src,0644)==0);
 assert(symlink(src,linkp)==0);assert(firewall_hook_file_stage(linkp,dir,".hook-",staged,sizeof(staged))!=0);
 assert(chmod(src,0660)==0);assert(firewall_hook_file_stage(src,dir,".hook-",staged,sizeof(staged))!=0);assert(chmod(src,0644)==0);
 assert(chmod(src,0602)==0);assert(firewall_hook_file_stage(src,dir,".hook-",staged,sizeof(staged))!=0);assert(chmod(src,0644)==0);
 assert(chmod(src,0666)==0);assert(firewall_hook_file_stage(src,dir,".hook-",staged,sizeof(staged))!=0);assert(chmod(src,0644)==0);
 assert(mkfifo(fifo,0600)==0);assert(firewall_hook_file_stage(fifo,dir,".hook-",staged,sizeof(staged))!=0);assert(unlink(fifo)==0);
 assert(link(src,hard)==0);assert(firewall_hook_file_stage(src,dir,".hook-",staged,sizeof(staged))!=0);assert(unlink(hard)==0);
 assert(chmod(dir,0755)==0);assert(firewall_hook_file_stage(src,dir,".hook-",staged,sizeof(staged))!=0);assert(chmod(dir,0700)==0);
 fd=open(src,O_WRONLY|O_TRUNC);assert(fd>=0&&ftruncate(fd,FIREWALL_HOOK_FILE_MAX_BYTES+1)==0);assert(close(fd)==0);
 assert(firewall_hook_file_stage(src,dir,".hook-",staged,sizeof(staged))!=0&&staged[0]=='\0');
 snprintf(staged,sizeof(staged),"%s/missing",dir);assert(firewall_hook_file_remove(staged)==0&&staged[0]=='\0');
 assert(unlink(linkp)==0);assert(unlink(src)==0);assert(unlink(sentinel)==0);assert(rmdir(dir)==0);assert(rmdir(root)==0);return 0;
}
