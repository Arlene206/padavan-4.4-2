#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../httpd_pidfile_policy.h"

struct state {
	char stage[PATH_MAX];
	unsigned int writes;
	int eintr_once, fail_write, fail_sync, fail_close, fail_rename;
};
static int create_stage(char *p, void *v)
{
	struct state *s = v;
	int fd = mkstemp(p);
	if (fd >= 0) strcpy(s->stage, p);
	return fd;
}
static ssize_t test_write(int fd, const void *b, size_t n, void *v)
{
	struct state *s = v;
	++s->writes;
	if (s->eintr_once && s->writes == 1) { errno = EINTR; return -1; }
	if (s->fail_write && s->writes > 1) { errno = ENOSPC; return -1; }
	if (n > 2) n = 2;
	return write(fd, b, n);
}
static int test_sync(int fd, void *v)
{
	struct state *s = v;
	if (s->fail_sync) { errno = EIO; return -1; }
	return fsync(fd);
}
static int test_close(int fd, void *v)
{
	struct state *s = v;
	int rc = close(fd);
	if (s->fail_close) { errno = EIO; return -1; }
	return rc;
}
static int test_rename(const char *a, const char *b, void *v)
{
	struct state *s = v;
	if (s->fail_rename) { errno = EXDEV; return -1; }
	return rename(a, b);
}
static httpd_pidfile_ops_t ops_for(struct state *s)
{
	httpd_pidfile_ops_t o;
	memset(&o, 0, sizeof(o));
	o.create = create_stage; o.write = test_write; o.sync = test_sync;
	o.close = test_close; o.rename = test_rename; o.context = s;
	return o;
}
static void put(const char *p, const char *v)
{
	FILE *f = fopen(p, "w");
	assert(f && fputs(v, f) >= 0 && fclose(f) == 0);
}
static void expect(const char *p, const char *v)
{
	char b[80];
	FILE *f = fopen(p, "r");
	assert(f && fgets(b, sizeof(b), f) && strcmp(b, v) == 0);
	assert(fclose(f) == 0);
}
static void stage_gone(struct state *s)
{
	struct stat st;
	assert(s->stage[0] && lstat(s->stage, &st) < 0 && errno == ENOENT);
}
static void test_atomic_replace(const char *path)
{
	struct state s;
	struct stat a, b;
	httpd_pidfile_ops_t o;
	put(path, "old\n"); assert(stat(path, &a) == 0);
	memset(&s, 0, sizeof(s)); o = ops_for(&s);
	assert(httpd_pidfile_publish(path, (pid_t)1234, &o) == 0);
	assert(stat(path, &b) == 0 && a.st_ino != b.st_ino);
	assert((b.st_mode & 0777) == 0644);
	expect(path, "1234\n"); assert(s.writes >= 2); stage_gone(&s);
}
static void test_symlink_replace(const char *path, const char *victim)
{
	struct state s;
	struct stat st;
	httpd_pidfile_ops_t o;
	put(victim, "do not truncate\n"); assert(symlink(victim, path) == 0);
	memset(&s, 0, sizeof(s)); o = ops_for(&s);
	assert(httpd_pidfile_publish(path, (pid_t)5678, &o) == 0);
	assert(lstat(path, &st) == 0 && S_ISREG(st.st_mode));
	expect(path, "5678\n"); expect(victim, "do not truncate\n");
}
static void test_short_write_and_eintr(const char *path)
{
	struct state s;
	httpd_pidfile_ops_t o;
	memset(&s, 0, sizeof(s)); s.eintr_once = 1; o = ops_for(&s);
	assert(httpd_pidfile_publish(path, (pid_t)987654, &o) == 0);
	assert(s.writes >= 4); expect(path, "987654\n");
}
static void fail_keeps_old(const char *path, int which, int error)
{
	struct state s;
	httpd_pidfile_ops_t o;
	put(path, "previous\n"); memset(&s, 0, sizeof(s));
	if (which == 1) s.fail_write = 1;
	if (which == 2) s.fail_sync = 1;
	if (which == 3) s.fail_close = 1;
	if (which == 4) s.fail_rename = 1;
	o = ops_for(&s); errno = 0;
	assert(httpd_pidfile_publish(path, (pid_t)321, &o) == -1);
	assert(errno == error); expect(path, "previous\n"); stage_gone(&s);
}
static void test_failures(const char *path)
{
	fail_keeps_old(path, 1, ENOSPC); fail_keeps_old(path, 2, EIO);
	fail_keeps_old(path, 3, EIO); fail_keeps_old(path, 4, EXDEV);
}
int main(void)
{
	char dir[] = "/tmp/httpd-pidfile.XXXXXX";
	char path[PATH_MAX], victim[PATH_MAX];
	assert(mkdtemp(dir));
	assert(snprintf(path, sizeof(path), "%s/httpd.pid", dir) > 0);
	assert(snprintf(victim, sizeof(victim), "%s/victim", dir) > 0);
	test_atomic_replace(path); assert(unlink(path) == 0);
	test_symlink_replace(path, victim); assert(unlink(path) == 0);
	test_short_write_and_eintr(path); test_failures(path);
	assert(unlink(path) == 0); assert(unlink(victim) == 0); assert(rmdir(dir) == 0);
	errno = 0;
	assert(httpd_pidfile_publish(NULL, (pid_t)1, NULL) == -1 && errno == EINVAL);
	assert(httpd_pidfile_publish("/tmp/pid", (pid_t)0, NULL) == -1 && errno == EINVAL);
	puts("HTTPD PID-file atomic publication regression: PASS");
	return 0;
}
