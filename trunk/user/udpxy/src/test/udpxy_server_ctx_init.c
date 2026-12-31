/* GNU89 lifecycle regression for UDPXY server context initialization. */
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>

#include "ctx.h"
#include "util.h"

FILE *g_flog = NULL;
const char IPv4_ALL[] = "0.0.0.0";

void
mperror(FILE *stream, int error, const char *format, ...)
{
    (void)stream;
    (void)error;
    (void)format;
}

static void
assert_context_released(const struct server_ctx *ctx)
{
    assert(ctx->cl == NULL);
    assert(ctx->clfree == 0);
    assert(ctx->clmax == 0);
    assert(ctx->lsockfd == -1);
    assert(ctx->cpipe[0] == -1);
    assert(ctx->cpipe[1] == -1);
}

static void
test_successful_init_and_idempotent_free(void)
{
    struct server_ctx ctx;
    int flags;

    memset(&ctx, 0xa5, sizeof(ctx));
    assert(init_server_ctx(&ctx, 4, "127.0.0.1", 4022, "239.1.2.3") == 0);
    assert(ctx.cl != NULL);
    assert(ctx.clfree == 4 && ctx.clmax == 4);
    assert(ctx.lsockfd == -1);
    assert(ctx.cpipe[0] >= 0 && ctx.cpipe[1] >= 0);

    flags = fcntl(ctx.cpipe[0], F_GETFL);
    assert(flags >= 0 && (flags & O_NONBLOCK) != 0);
    flags = fcntl(ctx.cpipe[1], F_GETFL);
    assert(flags >= 0 && (flags & O_NONBLOCK) != 0);

    /*
     * Fill the writer until EAGAIN. Since each write is PIPE_BUF-sized,
     * O_NONBLOCK must fail atomically rather than strand a worker process.
     */
    {
        char chunk[PIPE_BUF];
        ssize_t written;
        size_t writes = 0;

        memset(chunk, 0x5a, sizeof(chunk));
        do {
            written = write(ctx.cpipe[1], chunk, sizeof(chunk));
            if (written == (ssize_t)sizeof(chunk))
                ++writes;
            else if (written < 0 && errno == EINTR)
                continue;
            else
                break;
        } while (writes < 65536U);
        assert(writes > 0);
        assert(written == -1);
        assert(errno == EAGAIN || errno == EWOULDBLOCK);
    }

    free_server_ctx(&ctx);
    assert_context_released(&ctx);
    free_server_ctx(&ctx);
    assert_context_released(&ctx);
}

static void
test_allocation_overflow_fails_closed(void)
{
    struct server_ctx ctx;

    memset(&ctx, 0xa5, sizeof(ctx));
    assert(init_server_ctx(&ctx, (size_t)-1, "127.0.0.1",
                           4022, "239.1.2.3") != 0);
    assert(errno == EOVERFLOW);
    assert_context_released(&ctx);
}

static void
test_pipe_failure_releases_client_table_in_child(void)
{
    pid_t child;
    int status;

    child = fork();
    assert(child >= 0);
    if (child == 0) {
        struct server_ctx ctx;
        struct rlimit old_limit;
        struct rlimit low_limit;
        int rc;

        memset(&ctx, 0xa5, sizeof(ctx));
        if (getrlimit(RLIMIT_NOFILE, &old_limit) != 0)
            _exit(10);
        if (old_limit.rlim_max < 3 || old_limit.rlim_cur < 3)
            _exit(11);

        low_limit = old_limit;
        low_limit.rlim_cur = 3;
        if (setrlimit(RLIMIT_NOFILE, &low_limit) != 0)
            _exit(12);

        rc = init_server_ctx(&ctx, 4, "127.0.0.1",
                             4022, "239.1.2.3");
        if (rc == 0)
            _exit(13);
        if (ctx.cl != NULL || ctx.cpipe[0] != -1 ||
            ctx.cpipe[1] != -1 || ctx.lsockfd != -1)
            _exit(14);

        /* Repeated cleanup must not close stdin via a zero sentinel. */
        free_server_ctx(&ctx);
        if (ctx.cpipe[0] != -1 || ctx.cpipe[1] != -1 ||
            ctx.lsockfd != -1)
            _exit(15);
        if (setrlimit(RLIMIT_NOFILE, &old_limit) != 0)
            _exit(16);
        _exit(0);
    }

    assert(waitpid(child, &status, 0) == child);
    assert(WIFEXITED(status));
    assert(WEXITSTATUS(status) == 0);
}

int
main(void)
{
    test_successful_init_and_idempotent_free();
    test_allocation_overflow_fails_closed();
    test_pipe_failure_releases_client_table_in_child();

    puts("UDPXY server context initialization cleanup regression: PASS");
    return 0;
}
