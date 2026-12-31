#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "lpd_child_identity_policy.h"

static void
make_stat_record(char *record, size_t capacity, pid_t pid, const char *comm,
                 const char *state, const char *start_time)
{
    int length = snprintf(record, capacity,
        "%ld (%s) %s 1 2 3 0 -1 0 0 0 0 0 0 0 0 0 20 0 1 0 %s\n",
        (long)pid, comm, state, start_time);
    assert(length > 0 && (size_t)length < capacity);
}

static void
test_stat_parser_handles_parentheses_and_binds_pid(void)
{
    char record[256];
    unsigned long long start_time = 0;

    make_stat_record(record, sizeof(record), (pid_t)431,
                     "lpd (worker) with ) text", "S", "987654321");
    assert(lpd_child_parse_proc_stat(record, strlen(record), (pid_t)431,
                                     &start_time) == 0);
    assert(start_time == 987654321ULL);
    assert(errno == 0);

    errno = 0;
    assert(lpd_child_parse_proc_stat(record, strlen(record), (pid_t)432,
                                     &start_time) == -1);
    assert(errno == EPROTO);
}

static void
test_stat_parser_rejects_truncated_signed_and_invalid_records(void)
{
    char record[256];
    unsigned long long start_time = 0;

    make_stat_record(record, sizeof(record), (pid_t)431, "lpd", "S", "+1234");
    errno = 0;
    assert(lpd_child_parse_proc_stat(record, strlen(record), (pid_t)431,
                                     &start_time) == -1);
    assert(errno == EPROTO);

    make_stat_record(record, sizeof(record), (pid_t)431, "lpd", "?", "1234");
    errno = 0;
    assert(lpd_child_parse_proc_stat(record, strlen(record), (pid_t)431,
                                     &start_time) == -1);
    assert(errno == EPROTO);

    errno = 0;
    assert(lpd_child_parse_proc_stat("431 (lpd) S 1 2 3", 16,
                                     (pid_t)431, &start_time) == -1);
    assert(errno == EPROTO);

    make_stat_record(record, sizeof(record), (pid_t)431, "lpd", "S", "0");
    errno = 0;
    assert(lpd_child_parse_proc_stat(record, strlen(record), (pid_t)431,
                                     &start_time) == -1);
    assert(errno == EPROTO);
}

static void
test_stat_parser_rejects_overflow_and_embedded_nul(void)
{
    char record[256];
    char embedded_nul[] = "431 (lpd) S 1 2 3 0 -1 0 0 0 0 0 0 0 0 20 0 1 0 1234\n";
    unsigned long long start_time = 0;

    make_stat_record(record, sizeof(record), (pid_t)431, "lpd", "S",
                     "18446744073709551616");
    errno = 0;
    assert(lpd_child_parse_proc_stat(record, strlen(record), (pid_t)431,
                                     &start_time) == -1);
    assert(errno == ERANGE);

    embedded_nul[10] = '\0';
    errno = 0;
    assert(lpd_child_parse_proc_stat(embedded_nul, sizeof(embedded_nul) - 1U,
                                     (pid_t)431, &start_time) == -1);
    assert(errno == EINVAL);
}

static void
test_identity_classification_is_fail_closed(void)
{
    assert(lpd_child_identity_classify(0, 0, 123ULL, 123ULL) == 1);
    assert(errno == 0);
    assert(lpd_child_identity_classify(0, 0, 123ULL, 124ULL) == 0);
    assert(errno == ESRCH);
    assert(lpd_child_identity_classify(-1, ENOENT, 123ULL, 0ULL) == 0);
    assert(errno == 0);
    assert(lpd_child_identity_classify(-1, ESRCH, 123ULL, 0ULL) == 0);
    assert(errno == 0);
    assert(lpd_child_identity_classify(-1, EACCES, 123ULL, 0ULL) == -1);
    assert(errno == EACCES);
    assert(lpd_child_identity_classify(-1, 0, 123ULL, 0ULL) == -1);
    assert(errno == EIO);
    assert(lpd_child_identity_classify(0, 0, 0ULL, 123ULL) == -1);
    assert(errno == EINVAL);
}

static void
test_current_proc_stat_is_parseable(void)
{
    char path[64];
    char record[LPD_CHILD_STAT_BUFFER_SIZE];
    FILE *stream;
    size_t length;
    unsigned long long start_time = 0;
    int path_length = snprintf(path, sizeof(path), "/proc/%ld/stat", (long)getpid());

    assert(path_length > 0 && (size_t)path_length < sizeof(path));
    stream = fopen(path, "r");
    assert(stream != NULL);
    length = fread(record, 1, sizeof(record), stream);
    assert(!ferror(stream));
    assert(fclose(stream) == 0);
    assert(length > 0 && length < sizeof(record));
    assert(lpd_child_parse_proc_stat(record, length, getpid(), &start_time) == 0);
    assert(start_time > 0ULL);
}


static struct lpd_child_record *
make_registry_record(pid_t pid, unsigned long long start_time)
{
    struct lpd_child_record *record =
        (struct lpd_child_record *)malloc(sizeof(*record));

    assert(record != NULL);
    record->pid = pid;
    record->start_time = start_time;
    return record;
}

static void
test_reaped_pid_is_retired_before_callback_can_register_reused_pid(void)
{
    char *records[4];
    struct lpd_child_record *old_record;
    struct lpd_child_record *other_record;
    struct lpd_child_record *reused_record;
    int count = 2;
    int retired;

    old_record = make_registry_record((pid_t)431, 987654ULL);
    other_record = make_registry_record((pid_t)432, 123456ULL);
    records[0] = (char *)old_record;
    records[1] = (char *)other_record;
    records[2] = NULL;
    records[3] = NULL;

    retired = lpd_child_registry_retire_reaped_pid((pid_t)431, records, &count);
    assert(retired == 1);
    assert(count == 1);
    assert(records[0] == (char *)other_record);
    assert(records[1] == NULL);

    /*
     * Model the caller's completion callback: PID 431 is reused immediately
     * in the same clock tick, so its start_time can equal the retired value.
     * Only the new registration may remain visible to Countpid/Killchildren.
     */
    reused_record = make_registry_record((pid_t)431, 987654ULL);
    records[count++] = (char *)reused_record;
    assert(count == 2);
    assert(records[0] == (char *)other_record);
    assert(records[1] == (char *)reused_record);
    assert(reused_record->start_time == 987654ULL);

    free(other_record);
    free(reused_record);
}

static void
test_reap_retires_all_matching_records_and_rejects_invalid_registry(void)
{
    char *records[4];
    struct lpd_child_record *first;
    struct lpd_child_record *other;
    struct lpd_child_record *second;
    int count = 3;

    first = make_registry_record((pid_t)501, 777ULL);
    other = make_registry_record((pid_t)502, 888ULL);
    second = make_registry_record((pid_t)501, 777ULL);
    records[0] = (char *)first;
    records[1] = (char *)other;
    records[2] = (char *)second;
    records[3] = NULL;

    assert(lpd_child_registry_retire_reaped_pid((pid_t)501, records, &count) == 2);
    assert(count == 1);
    assert(records[0] == (char *)other);
    assert(records[1] == NULL);
    free(other);

    errno = 0;
    assert(lpd_child_registry_retire_reaped_pid((pid_t)0, records, &count) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(lpd_child_registry_retire_reaped_pid((pid_t)502, NULL, &count) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(lpd_child_registry_retire_reaped_pid((pid_t)502, records, NULL) == -1);
    assert(errno == EINVAL);
}

int
main(void)
{
    test_stat_parser_handles_parentheses_and_binds_pid();
    test_stat_parser_rejects_truncated_signed_and_invalid_records();
    test_stat_parser_rejects_overflow_and_embedded_nul();
    test_identity_classification_is_fail_closed();
    test_current_proc_stat_is_parseable();
    test_reaped_pid_is_retired_before_callback_can_register_reused_pid();
    test_reap_retires_all_matching_records_and_rejects_invalid_registry();
    puts("LPRng child PID-generation policy regression: PASS");
    return 0;
}
