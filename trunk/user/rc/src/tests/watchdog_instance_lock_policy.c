#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include "watchdog_instance_lock_policy.h"

enum { STAT_VALID, STAT_BAD_TYPE, STAT_BAD_OWNER, STAT_BAD_LINKS, STAT_BAD_MODE };
static int fake_stat_state;
static int seen_flags;
static mode_t seen_mode;
static unsigned int close_calls;

static int test_open(const char *path, int flags, mode_t mode)
{
	seen_flags=flags; seen_mode=mode; return open(path,flags,mode);
}
static int test_stat(int fd, struct stat *st)
{
	if(fstat(fd,st)<0)return -1;
	st->st_uid=0; st->st_nlink=1; st->st_mode=(st->st_mode&S_IFMT)|0600;
	switch(fake_stat_state) {
	case STAT_BAD_TYPE: st->st_mode=S_IFIFO|0600; break;
	case STAT_BAD_OWNER: st->st_uid=1; break;
	case STAT_BAD_LINKS: st->st_nlink=2; break;
	case STAT_BAD_MODE: st->st_mode|=0020; break;
	default: break;
	}
	return 0;
}
static int test_flock(int fd,int op){return flock(fd,op);}
static int test_close(int fd){++close_calls;return close(fd);}
static int acquire(const char *path,int *fd)
{
	return watchdog_instance_lock_acquire_with_ops(
		path,fd,test_open,test_stat,test_flock,test_close);
}

static void test_metadata_rejection(void)
{
	struct stat st;
	memset(&st,0,sizeof(st)); st.st_mode=S_IFREG|0600; st.st_uid=0; st.st_nlink=1;
	assert(watchdog_instance_lock_validate_stat(&st)==0);
	assert(watchdog_instance_lock_validate_stat(NULL)==EINVAL);
	st.st_mode=S_IFIFO|0600; assert(watchdog_instance_lock_validate_stat(&st)==EPERM);
	st.st_mode=S_IFREG|0600; st.st_uid=1; assert(watchdog_instance_lock_validate_stat(&st)==EPERM);
	st.st_uid=0; st.st_nlink=2; assert(watchdog_instance_lock_validate_stat(&st)==EPERM);
	st.st_nlink=1; st.st_mode|=0020; assert(watchdog_instance_lock_validate_stat(&st)==EPERM);
}
static void test_untrusted_files_close_descriptor(void)
{
	char path[]="/tmp/padavan-watchdog-lock.XXXXXX";
	int seed,fd,status,state;
	seed=mkstemp(path); assert(seed>=0); assert(fchmod(seed,0600)==0); assert(close(seed)==0);
	for(state=STAT_BAD_TYPE;state<=STAT_BAD_MODE;++state) {
		fake_stat_state=state; close_calls=0; fd=-1; status=acquire(path,&fd);
		assert(status==EPERM); assert(errno==EPERM); assert(fd==-1); assert(close_calls==1);
	}
	assert(unlink(path)==0);
}
static void test_exclusive_lock_contention_and_release(void)
{
	char path[]="/tmp/padavan-watchdog-lock.XXXXXX";
	int seed,owner,contender,replacement,status;
	seed=mkstemp(path); assert(seed>=0); assert(fchmod(seed,0600)==0); assert(close(seed)==0);
	fake_stat_state=STAT_VALID; owner=-1; seen_flags=0; seen_mode=0;
	status=acquire(path,&owner); assert(status==0); assert(owner>=0);
	assert((seen_flags&O_CREAT)!=0); assert((seen_flags&O_RDWR)!=0);
	assert((seen_flags&O_CLOEXEC)!=0); assert((seen_flags&O_NOFOLLOW)!=0); assert(seen_mode==0600);
	contender=-1; status=acquire(path,&contender);
	assert(status==EWOULDBLOCK||status==EAGAIN); assert(errno==status); assert(contender==-1);
	assert(close(owner)==0);
	replacement=-1; assert(acquire(path,&replacement)==0); assert(replacement>=0);
	assert(close(replacement)==0); assert(unlink(path)==0);
}
static void test_invalid_arguments_fail_closed(void)
{
	char path[]="/tmp/padavan-watchdog-lock.XXXXXX";
	int seed,fd=7;
	assert(watchdog_instance_lock_acquire_with_ops(NULL,&fd,test_open,test_stat,test_flock,test_close)==EINVAL);
	assert(fd==-1);
	assert(watchdog_instance_lock_acquire_with_ops(path,NULL,test_open,test_stat,test_flock,test_close)==EINVAL);
	assert(watchdog_instance_lock_acquire_with_ops(path,&fd,NULL,test_stat,test_flock,test_close)==EINVAL);
	/* Exercise the production wrapper so its static default operations stay
	 * covered by this translation unit's strict -Werror build. */
	assert(watchdog_instance_lock_acquire(NULL,&fd)==EINVAL);
	assert(fd==-1);
	assert(watchdog_instance_lock_acquire(path,NULL)==EINVAL);
	seed=mkstemp(path); assert(seed>=0); assert(close(seed)==0);
	assert(acquire(path,&fd)==0); assert(fd>=0); assert(close(fd)==0); assert(unlink(path)==0);
}
int main(void)
{
	test_metadata_rejection(); test_untrusted_files_close_descriptor();
	test_exclusive_lock_contention_and_release(); test_invalid_arguments_fail_closed();
	puts("Watchdog singleton advisory-lock regression: PASS"); return 0;
}
