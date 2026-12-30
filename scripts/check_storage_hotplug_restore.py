#!/usr/bin/env python3
"""Check firmware-abort storage restore identity and fresh-inventory gates."""
from pathlib import Path


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for index in range(brace, len(source)):
        if source[index] == "{":
            depth += 1
        elif source[index] == "}":
            depth -= 1
            if depth == 0:
                return source[start:index + 1]
    raise AssertionError(f"unterminated function: {signature}")


root = Path(__file__).resolve().parents[1]
source = (root / "trunk/user/rc/src/hotplug_stor.c").read_text()
policy = (root / "trunk/user/rc/src/storage_hotplug_restore_policy.h").read_text()
test = (root / "trunk/user/rc/src/tests/storage_hotplug_restore_policy.c").read_text()

identity = function_body(
    source, "storage_hotplug_current_disk_identity_confirmed("
)
assert "storage_hotplug_restore_disk_identity_confirmed(" in identity
for field in (
    "vendor", "model", "port_root", "major", "minor", "size_in_kilobytes"
):
    assert f"snapshot_disk->{field}" in identity
    assert f"current_disk->{field}" in identity

active = function_body(
    source, "storage_hotplug_current_device_is_active("
)
swapon = function_body(
    source, "storage_hotplug_current_device_is_swapon("
)
for inventory in (active, swapon):
    assert "const disk_info_t *snapshot_disk" in inventory
    assert "read_disk_data_checked(&disks_info)" in inventory
    assert "storage_hotplug_current_disk_identity_confirmed(" in inventory
    assert "strcmp(disk->device, snapshot_disk->device)" in inventory

assert active.index("storage_hotplug_current_disk_identity_confirmed(") < active.index(
    "storage_hotplug_partition_was_active("
)
assert swapon.index("storage_hotplug_current_disk_identity_confirmed(") < swapon.index(
    "partition->swapon"
)

restore = function_body(
    source, "storage_hotplug_restore_one_device("
)
active_check = "storage_hotplug_current_device_is_active(\n\t\trestore_context->snapshot_disk, device_name)"
swap_check = "storage_hotplug_current_device_is_swapon(\n\t\t\trestore_context->snapshot_disk, device_name)"
assert restore.count(active_check) == 2
assert swap_check in restore
add_success = restore.index("if (status == 0)")
post_add_inventory = restore.index(active_check, add_success)
confirmed = restore.index("storage_hotplug_restore_confirmed_add_status(", post_add_inventory)
assert add_success < post_add_inventory < confirmed

assert "storage_hotplug_restore_disk_identity_confirmed(" in policy
assert "errno = ESTALE;" in policy
assert "test_restore_rejects_replacement_disk_in_fresh_inventory" in test
assert "assert(errno == ESTALE);" in test

print("Firmware-abort storage restore revalidates disk identity on fresh mount/swap inventories: PASS")
