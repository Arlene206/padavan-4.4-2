#!/usr/bin/env python3
"""Verify DHCP route teardown follows the persisted route ownership manifest."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
src = (ROOT / "trunk/user/rc/src/net_wan.c").read_text()
policy = (ROOT / "trunk/user/rc/src/dhcp_route_ownership.h").read_text()
test = (ROOT / "trunk/user/rc/src/tests/dhcp_route_ownership.c").read_text()
workflow = (ROOT / ".github/workflows/wan-route-status.yml").read_text()

body = src.split("static int\ncontrol_dhcp_routes(", 1)[1].split(
    "\nint\nadd_dhcp_routes(", 1
)[0]
assert "dhcp_route_cleanup_owned(owner)" in body
iptv_deconfig = src.split("manv_route_deconfig(", 1)[1].split("\\n}", 1)[0]
assert "route_result = control_dhcp_routes(" in iptv_deconfig
assert '"manv_", route_storage[0]' in iptv_deconfig
assert "strcmp(entries[i].owner, owner) != 0" in policy
assert "entries[i].ifname, ifname" not in policy
assert 'DHCP_ROUTE_OWNERSHIP_MAGIC "PADAVAN-DHCP-ROUTES 2"' in policy
assert 'sscanf(line, "%15s %15s %15s %15s %15s %15s %c"' in policy
assert 'metric_value = strtol(metric_text, &metric_end, 10);' in policy
assert "errno == ERANGE" in policy
assert r"*metric_end != '\0'" in policy
assert "metric_value < 0" in policy
assert "metric_value >= INT_MAX" in policy
assert "entry.metric = (int)metric_value;" in policy
for field in ("ifname", "owner", "destination", "gateway", "netmask"):
    assert "memchr(entry->" + field + ", '\\0'," in policy
assert "length < IFNAMSIZ" in policy
assert "length < sizeof(((struct dhcp_route_ownership_entry *)0)->owner)" in policy
assert "unterminated_ifname" in test and "unterminated_owner" in test
assert "&entry.metric" not in policy
assert "Service ownership survives changes to interface and metric." in test
assert "route_del(" not in body
assert "dhcp_route_add_owned(" in body
assert "dhcp_route_ownership_add_ex(" in src
assert "route may remain installed without ownership tracking" in src
assert "dhcp_route_ownership_cleanup_ex(" in src
assert "dhcp_route_ownership_cleanup_snapshot_ex(" in policy
cleanup_ex = policy.split("dhcp_route_ownership_cleanup_snapshot_ex(", 1)[1].split(
    "\nstatic inline int\ndhcp_route_ownership_cleanup_ex(", 1
)[0]
cleanup_wrapper = policy.split(
    "\nstatic inline int\ndhcp_route_ownership_cleanup_ex(", 1
)[1].split("\nstatic inline int\ndhcp_route_ownership_cleanup(", 1)[0]
assert "return dhcp_route_ownership_cleanup_snapshot_ex(" in cleanup_wrapper
assert "NULL, NULL, rollback_status" in cleanup_wrapper
assert "(snapshot_entries == NULL) != (snapshot_count == NULL)" in cleanup_ex
assert "snapshot[snapshot_used++] = entries[i];" in cleanup_ex
assert "dhcp_route_ownership_save_ex(" in cleanup_ex
assert "if (!manifest_published && add_operation)" in cleanup_ex
assert "deleted[deleted_count++] = entries[i];" in cleanup_ex
assert "add_operation(\n\t\t\t\t\tcontext, &deleted[i - 1U])" in cleanup_ex
assert "dhcp_route_ownership_add_kernel_route" in src.split(
    "dhcp_route_cleanup_owned(", 1
)[1].split("control_dhcp_routes(", 1)[0]
assert "rollback_status" in src.split(
    "dhcp_route_cleanup_owned(", 1
)[1].split("control_dhcp_routes(", 1)[0]
assert "test_cleanup_restores_routes_when_manifest_save_fails_before_publish" in test
assert "dhcp_ownership_file_fsync_error = EIO" in test
assert "assert(fake.add_count == 2U);" in test
assert "assert(fake.delete_count == 2U);" in test
assert '#include "rc_io_retry_policy.h"' in policy
assert "rc_io_retry_on_eintr(errno, &interruptions)" in policy
assert "test_lock_eintr_retry_budget" in test
assert "DHCP_ROUTE_OWNERSHIP_FLOCK" in policy
assert '#define DHCP_ROUTE_OWNERSHIP_FILE "/tmp/.dhcp-route-ownership/owned.state"' in src
assert "dhcp_route_ownership_parent_prepare" in policy
assert "st.st_uid != 0" in policy and "S_ISVTX" in policy
assert "test_manifest_parent_directory_security" in test
assert "DHCP_ROUTE_OWNERSHIP_MAGIC" in policy
assert "EEXIST" in policy
assert "entries[count++] = *entry;" in policy
assert "dhcp_route_ownership_save(path, entries, count)" in policy
assert '#include "config_file_sync.h"' in policy
save_start = policy.index("static inline int" + chr(10) + "dhcp_route_ownership_save_ex(")
save_end = policy.index(chr(10) + "static inline int" + chr(10) + "dhcp_route_ownership_save(", save_start)
save_body = policy[save_start:save_end]
assert "config_file_sync_fd(fileno(stream))" in save_body
assert save_body.index("rename(staged_path, path)") < save_body.index(
    "config_file_sync_parent(path)"
)
assert "test_manifest_directory_fsync_after_rename" in test
assert "dhcp_ownership_directory_fsync_error = EIO" in test
add_ex = policy.split("dhcp_route_ownership_add_ex(", 1)[1].split(
    "dhcp_route_ownership_add(", 1
)[0]
assert add_ex.index("i == count && count >= DHCP_ROUTE_OWNERSHIP_MAX_RECORDS") < add_ex.index("add_operation(context, entry)")
assert "*rollback_status = delete_status" in add_ex
assert "rollback_status" in add_ex
assert "dhcp_route_ownership_save_ex(" in add_ex
assert "manifest_published" in add_ex
assert "if (!shared_route && !manifest_published)" in add_ex
assert "if (published)" in policy
assert "*published = 1;" in policy
assert "test_add_keeps_route_when_directory_sync_fails_after_manifest_publish" in test
assert "assert(fake.delete_count == 0U);" in test
assert "assert(count == 1U);" in test
assert "assert(fake.delete_count == 1U);" in test
route_match = policy.split(
    "dhcp_route_ownership_kernel_route_matches(", 1
)[1].split("\nstatic inline int", 1)[0]
assert "left->owner" not in route_match and "right->owner" not in route_match
assert "dhcp_route_ownership_kernel_route_matches(&entries[i], entry)" in add_ex
cleanup = cleanup_ex
assert "dhcp_route_ownership_kernel_route_matches(" in cleanup
assert "if (shared_route)" in cleanup
assert "dhcp_route_ownership_add_ex(" in policy
assert "if (delete_status == 0) {" in cleanup_ex
assert "if (delete_status == ESRCH || delete_status == ENOENT)" in cleanup_ex
assert "remaining[kept++] = entries[i];" in policy
assert "An untracked pre-existing route (EEXIST) is never claimed" in test
assert "Two DHCP services can legitimately share one kernel route, including" in test
assert "shared_fake.add_status = EEXIST;" in test
assert "assert(shared_fake.delete_count == 0);" in test
assert "assert(shared_fake.delete_count == 1);" in test
assert "assert(shared_fake.delete_count == 2);" in test
assert "full manifest must be detected before the route-add callback" in test
assert "capacity_fake.add_count == 0 && capacity_fake.delete_count == 0" in test
assert "rollback_status == EIO" in test
assert "failed kernel rollback" in test
assert "A failed delete retains ownership for a later retry." in test
assert "Malformed/symlink state fails closed" in test
assert 'dhcp_route_ownership_owner_is_valid("wan0_")' in test
assert 'dhcp_route_ownership_owner_is_valid("wan0-x_")' in test
assert "symlinked lock file must fail closed" in test
assert "fake.add_count == add_before" in test
for metric in ("2147483648", "2147483647", "999999999999999", "-1", "7junk"):
    assert 'write_metric_manifest(path, "' + metric + '")' in test
assert "Compile and run DHCP route ownership manifest regression" in workflow
assert '"trunk/user/rc/src/dhcp_route_ownership.h"' in workflow
assert '"trunk/user/rc/src/tests/dhcp_route_ownership.c"' in workflow
load_start = policy.index("static inline int" + chr(10) + "dhcp_route_ownership_load(")
load_end = policy.index(
    chr(10) + "static inline int" + chr(10) + "dhcp_route_ownership_save_ex(",
    load_start,
)
load_body = policy[load_start:load_end]
assert "DHCP_ROUTE_OWNERSHIP_FGETS" in load_body
assert "DHCP_ROUTE_OWNERSHIP_FERROR" in load_body
assert "status = DHCP_ROUTE_OWNERSHIP_FERROR(stream) ?" in load_body
assert "errno = status;" in load_body
assert "test_manifest_read_errors" in test
assert "dhcp_ownership_fgets_fail_after = 0;" in test
assert "dhcp_ownership_fgets_fail_after = 1;" in test
print("DHCP route manifest I/O errors preserve errno and fail closed: PASS")
