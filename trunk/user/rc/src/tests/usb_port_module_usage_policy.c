#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "usb_port_module_usage_policy.h"

typedef struct {
    struct dirent entries[4];
    size_t entry_count;
    size_t next_entry;
    int open_error;
    int read_error;
    int close_error;
    int open_calls;
    int read_calls;
    int close_calls;
    char opened_path[128];
} module_fixture_t;

static module_fixture_t fixture;

static DIR *
fake_open_dir(const char *path)
{
    fixture.open_calls++;
    snprintf(fixture.opened_path, sizeof(fixture.opened_path), "%s", path);
    if (fixture.open_error != 0) {
        errno = fixture.open_error;
        return NULL;
    }
    return (DIR *)&fixture;
}

static struct dirent *
fake_read_dir(DIR *dir)
{
    assert((void *)dir == (void *)&fixture);
    fixture.read_calls++;
    if (fixture.next_entry < fixture.entry_count)
        return &fixture.entries[fixture.next_entry++];
    if (fixture.read_error != 0)
        errno = fixture.read_error;
    return NULL;
}

static int
fake_close_dir(DIR *dir)
{
    assert((void *)dir == (void *)&fixture);
    fixture.close_calls++;
    if (fixture.close_error != 0) {
        errno = fixture.close_error;
        return -1;
    }
    return 0;
}

static const usb_port_module_usage_ops_t fake_ops = {
    fake_open_dir,
    fake_read_dir,
    fake_close_dir
};

static const char *const port_prefixes[] = {
    "1-1", "1-2", "2-1", "2-2"
};

static void
reset_fixture(void)
{
    memset(&fixture, 0, sizeof(fixture));
}

static void
add_entry(const char *name)
{
    assert(fixture.entry_count <
           sizeof(fixture.entries) / sizeof(fixture.entries[0]));
    snprintf(fixture.entries[fixture.entry_count].d_name,
             sizeof(fixture.entries[fixture.entry_count].d_name),
             "%s", name);
    fixture.entry_count++;
}

static void
test_matching_port_is_reported_after_complete_scan(void)
{
    int used = -1;
    int status;

    reset_fixture();
    add_entry(".");
    add_entry("1-1.3:1.0");
    status = usb_port_module_usage_status("usblp", port_prefixes, 4,
                                          &fake_ops, &used);
    assert(status == 0);
    assert(used == 1);
    assert(fixture.open_calls == 1);
    assert(fixture.close_calls == 1);
    assert(strcmp(fixture.opened_path,
                  "/sys/module/usblp/drivers/usb:usblp") == 0);
}

static void
test_near_prefix_port_does_not_match_another_root_port(void)
{
    int used = -1;
    int status;

    reset_fixture();
    add_entry("1-10:1.0");
    add_entry("1-11.2:1.0");
    status = usb_port_module_usage_status("usblp", port_prefixes, 4,
                                          &fake_ops, &used);
    assert(status == 0);
    assert(used == 0);
    assert(usb_port_module_usage_port_matches("1-1.3:1.0", "1-1"));
    assert(usb_port_module_usage_port_matches("1-1:1.0", "1-1"));
    assert(!usb_port_module_usage_port_matches("1-10:1.0", "1-1"));
    assert(!usb_port_module_usage_port_matches("1-11.2:1.0", "1-1"));
}

static void
test_complete_scan_without_matching_port_reports_unused(void)
{
    int used = -1;
    int status;

    reset_fixture();
    add_entry(".");
    add_entry("3-1:1.0");
    status = usb_port_module_usage_status("usblp", port_prefixes, 4,
                                          &fake_ops, &used);
    assert(status == 0);
    assert(used == 0);
    assert(fixture.close_calls == 1);
}

static void
test_absent_module_directory_is_unused(void)
{
    int used = -1;
    int status;

    reset_fixture();
    fixture.open_error = ENOENT;
    status = usb_port_module_usage_status("usblp", port_prefixes, 4,
                                          &fake_ops, &used);
    assert(status == 0);
    assert(used == 0);
    assert(fixture.close_calls == 0);
}

static void
test_permission_denied_does_not_mean_unused(void)
{
    int used = -1;
    int status;

    reset_fixture();
    fixture.open_error = EACCES;
    status = usb_port_module_usage_status("usblp", port_prefixes, 4,
                                          &fake_ops, &used);
    assert(status == EACCES);
    assert(used == 0);
    assert(fixture.close_calls == 0);
}

static void
test_read_error_after_partial_scan_is_unknown(void)
{
    int used = -1;
    int status;

    reset_fixture();
    add_entry("1-1.3:1.0");
    fixture.read_error = EIO;
    status = usb_port_module_usage_status("usblp", port_prefixes, 4,
                                          &fake_ops, &used);
    assert(status == EIO);
    assert(used == 0);
    assert(fixture.close_calls == 1);
}

static void
test_close_error_does_not_publish_a_partial_result(void)
{
    int used = -1;
    int status;

    reset_fixture();
    add_entry("1-1.3:1.0");
    fixture.close_error = EBADF;
    status = usb_port_module_usage_status("usblp", port_prefixes, 4,
                                          &fake_ops, &used);
    assert(status == EBADF);
    assert(used == 0);
    assert(fixture.close_calls == 1);
}

static void
test_non_directory_open_failure_is_not_absence(void)
{
    int used = -1;
    int status;

    reset_fixture();
    fixture.open_error = ENOTDIR;
    status = usb_port_module_usage_status("usblp", port_prefixes, 4,
                                          &fake_ops, &used);
    assert(status == ENOTDIR);
    assert(used == 0);
}

static void
test_module_component_and_path_length_are_validated(void)
{
    char long_module[96];
    int used = -1;
    int status;

    reset_fixture();
    status = usb_port_module_usage_status("../usblp", port_prefixes, 4,
                                          &fake_ops, &used);
    assert(status == EINVAL);
    assert(fixture.open_calls == 0);

    memset(long_module, 'a', sizeof(long_module) - 1);
    long_module[sizeof(long_module) - 1] = '\0';
    status = usb_port_module_usage_status(long_module, port_prefixes, 4,
                                          &fake_ops, &used);
    assert(status == ENAMETOOLONG);
    assert(fixture.open_calls == 0);
}

static void
test_invalid_operations_and_prefixes_are_rejected(void)
{
    int used = -1;
    const char *const bad_prefixes[] = { "1-1", NULL };
    usb_port_module_usage_ops_t missing_ops = {
        fake_open_dir, NULL, fake_close_dir
    };

    reset_fixture();
    assert(usb_port_module_usage_status("usblp", port_prefixes, 4,
                                        NULL, &used) == EINVAL);
    assert(usb_port_module_usage_status("usblp", port_prefixes, 4,
                                        &missing_ops, &used) == EINVAL);
    assert(usb_port_module_usage_status("usblp", bad_prefixes, 2,
                                        &fake_ops, &used) == EINVAL);
    assert(usb_port_module_usage_status("usblp", port_prefixes, 4,
                                        &fake_ops, NULL) == EINVAL);
    assert(fixture.open_calls == 0);
}

int
main(void)
{
    test_matching_port_is_reported_after_complete_scan();
    test_complete_scan_without_matching_port_reports_unused();
    test_near_prefix_port_does_not_match_another_root_port();
    test_absent_module_directory_is_unused();
    test_permission_denied_does_not_mean_unused();
    test_read_error_after_partial_scan_is_unknown();
    test_close_error_does_not_publish_a_partial_result();
    test_non_directory_open_failure_is_not_absence();
    test_module_component_and_path_length_are_validated();
    test_invalid_operations_and_prefixes_are_rejected();
    puts("USB module port scan tri-state regression: PASS");
    return 0;
}
