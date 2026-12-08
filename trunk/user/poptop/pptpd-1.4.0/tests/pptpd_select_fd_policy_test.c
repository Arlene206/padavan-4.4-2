#include <assert.h>
#include <stdio.h>
#include <arpa/inet.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../pptpd_select_fd_policy.h"

static void
test_descriptor_zero_and_fd_set_boundaries(void)
{
        assert(pptpd_select_fd_is_safe(0));
        assert(pptpd_select_fd_is_safe(1));
        assert(pptpd_select_fd_is_safe(FD_SETSIZE - 1));
        assert(!pptpd_select_fd_is_safe(-1));
        assert(!pptpd_select_fd_is_safe(FD_SETSIZE));
        assert(!pptpd_select_fd_is_safe(FD_SETSIZE + 1));
}

static void
test_select_nfds_tracks_the_highest_descriptor(void)
{
        fd_set read_set;
        int max_nfds = 0;

        FD_ZERO(&read_set);
        assert(pptpd_select_add_fd(&read_set, 0, &max_nfds) == 0);
        assert(max_nfds == 1 && FD_ISSET(0, &read_set));
        assert(pptpd_select_add_fd(&read_set, 8, &max_nfds) == 0);
        assert(max_nfds == 9 && FD_ISSET(8, &read_set));
        assert(pptpd_select_add_fd(&read_set, 3, &max_nfds) == 0);
        assert(max_nfds == 9 && FD_ISSET(3, &read_set));

        errno = 0;
        assert(pptpd_select_add_fd(&read_set, FD_SETSIZE, &max_nfds) == -1);
        assert(errno == EINVAL);
        assert(max_nfds == 9);
        assert(FD_ISSET(8, &read_set));
}

static void
test_tcp_select_waits_for_complete_header(void)
{
        int listener;
        int accepted;
        int to_child[2];
        int from_child[2];
        int previous_lowat;
        int child_status;
        struct sockaddr_in address;
        socklen_t address_length;
        pid_t child;
        fd_set read_set;
        struct timeval timeout;
        char signal_byte;
        char observed[12];
        static const char expected[] = "PPTPHEADER12";
        static const char first_part[] = "PPTP";
        static const char second_part[] = "HEADER12";

        listener = socket(AF_INET, SOCK_STREAM, 0);
        assert(listener >= 0);
        memset(&address, 0, sizeof(address));
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        address.sin_port = htons(0);
        assert(bind(listener, (struct sockaddr *)&address, sizeof(address)) == 0);
        assert(listen(listener, 1) == 0);
        address_length = (socklen_t)sizeof(address);
        assert(getsockname(listener, (struct sockaddr *)&address,
                           &address_length) == 0);
        assert(pipe(to_child) == 0);
        assert(pipe(from_child) == 0);

        child = fork();
        assert(child >= 0);
        if (child == 0) {
                int client;

                close(listener);
                close(to_child[1]);
                close(from_child[0]);
                client = socket(AF_INET, SOCK_STREAM, 0);
                if (client < 0 ||
                    connect(client, (struct sockaddr *)&address,
                            sizeof(address)) != 0)
                        _exit(1);
                if (write(client, first_part, sizeof(first_part) - 1) !=
                    (ssize_t)(sizeof(first_part) - 1))
                        _exit(2);
                if (write(from_child[1], "x", 1) != 1)
                        _exit(3);
                if (read(to_child[0], &signal_byte, 1) != 1)
                        _exit(4);
                if (write(client, second_part, sizeof(second_part) - 1) !=
                    (ssize_t)(sizeof(second_part) - 1))
                        _exit(5);
                close(client);
                close(from_child[1]);
                close(to_child[0]);
                _exit(0);
        }

        close(to_child[0]);
        close(from_child[1]);
        accepted = accept(listener, NULL, NULL);
        assert(accepted >= 0);
        assert(pptpd_select_fd_is_safe(accepted));

        /*
         * First observe the prefix with the normal low-water mark. This makes
         * the subsequent negative select assertion independent of TCP timing.
         */
        FD_ZERO(&read_set);
        FD_SET(accepted, &read_set);
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;
        assert(select(accepted + 1, &read_set, NULL, NULL, &timeout) == 1);
        assert(recv(accepted, observed, sizeof(first_part) - 1, MSG_PEEK) ==
               (ssize_t)(sizeof(first_part) - 1));
        assert(memcmp(observed, first_part, sizeof(first_part) - 1) == 0);
        assert(read(from_child[0], &signal_byte, 1) == 1);

        assert(pptpd_select_set_receive_low_water(
                   accepted, (int)sizeof(expected) - 1, &previous_lowat) == 0);
        FD_ZERO(&read_set);
        FD_SET(accepted, &read_set);
        timeout.tv_sec = 0;
        timeout.tv_usec = 50000;
        assert(select(accepted + 1, &read_set, NULL, NULL, &timeout) == 0);

        assert(write(to_child[1], "x", 1) == 1);
        FD_ZERO(&read_set);
        FD_SET(accepted, &read_set);
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;
        assert(select(accepted + 1, &read_set, NULL, NULL, &timeout) == 1);
        assert(recv(accepted, observed, sizeof(observed), MSG_PEEK) ==
               (ssize_t)sizeof(observed));
        assert(memcmp(observed, expected, sizeof(observed)) == 0);
        assert(pptpd_select_restore_receive_low_water(
                   accepted, previous_lowat) == 0);

        close(accepted);
        close(listener);
        close(to_child[1]);
        close(from_child[0]);
        assert(waitpid(child, &child_status, 0) == child);
        assert(WIFEXITED(child_status) && WEXITSTATUS(child_status) == 0);
}

static void
test_read_set_is_rebuilt_for_each_select_attempt(void)
{
        fd_set read_set;
        int max_fd;

        FD_ZERO(&read_set);
        FD_SET(1, &read_set);
        assert(pptpd_select_prepare_read_set(
                   &read_set, 0, FD_SETSIZE - 1, 1, &max_fd) == 0);
        assert(FD_ISSET(0, &read_set));
        assert(FD_ISSET(FD_SETSIZE - 1, &read_set));
        assert(!FD_ISSET(1, &read_set));
        assert(max_fd == FD_SETSIZE - 1);

        /* A retry with no listener must also clear the old listener bit. */
        assert(pptpd_select_prepare_read_set(
                   &read_set, 0, 7, 0, &max_fd) == 0);
        assert(!FD_ISSET(0, &read_set));
        assert(FD_ISSET(7, &read_set));
        assert(!FD_ISSET(FD_SETSIZE - 1, &read_set));
        assert(max_fd == 7);

        errno = 0;
        assert(pptpd_select_prepare_read_set(
                   &read_set, FD_SETSIZE, 7, 1, &max_fd) == -1);
        assert(errno == EINVAL);
        errno = 0;
        assert(pptpd_select_prepare_read_set(
                   &read_set, 0, FD_SETSIZE, 0, &max_fd) == -1);
        assert(errno == EINVAL);
}

static void
test_client_timeout_preserves_deadline_across_interruptions(void)
{
        struct timeval started_at = { 100, 900000 };
        struct timeval now = { 101, 100000 };
        struct timeval remaining;

        assert(pptpd_select_timeout_remaining(
                   &started_at, 10, &now, &remaining) == 1);
        assert(remaining.tv_sec == 9 && remaining.tv_usec == 800000);

        now.tv_sec = 105;
        now.tv_usec = 400000;
        assert(pptpd_select_timeout_remaining(
                   &started_at, 10, &now, &remaining) == 1);
        assert(remaining.tv_sec == 5 && remaining.tv_usec == 500000);

        now.tv_sec = 110;
        now.tv_usec = 900000;
        assert(pptpd_select_timeout_remaining(
                   &started_at, 10, &now, &remaining) == 0);
        assert(remaining.tv_sec == 0 && remaining.tv_usec == 0);

        now.tv_sec = 99;
        now.tv_usec = 900000;
        errno = 0;
        assert(pptpd_select_timeout_remaining(
                   &started_at, 10, &now, &remaining) == -1);
        assert(errno == EINVAL);

        assert(pptpd_select_timeout_remaining(
                   &started_at, 0, &started_at, &remaining) == 0);
}

int
main(void)
{
        test_descriptor_zero_and_fd_set_boundaries();
        test_select_nfds_tracks_the_highest_descriptor();
        test_tcp_select_waits_for_complete_header();
        test_read_set_is_rebuilt_for_each_select_attempt();
        test_client_timeout_preserves_deadline_across_interruptions();
        puts("PoPToP select descriptor and timeout policy regression: PASS");
        return 0;
}
