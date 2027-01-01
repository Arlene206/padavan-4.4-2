#!/usr/bin/env python3
"""Check that GPIO sysfs/device-tree discovery retries transient scan failures."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/shared/src/gpioutils.c").read_text()


def function_body(signature):
    start = SOURCE.index(signature)
    opening = SOURCE.index("{", start)
    depth = 0
    for index in range(opening, len(SOURCE)):
        if SOURCE[index] == "{":
            depth += 1
        elif SOURCE[index] == "}":
            depth -= 1
            if depth == 0:
                return SOURCE[opening : index + 1]
    raise AssertionError(f"unterminated {signature}")


for name, cache, directory, mask in (
    ("search_gpio_btn", "btns", "dts_dir", "found_btns"),
):
    body = function_body(f"{name}(void)")
    assert f"static int {cache} = -1;" in body
    assert f"gpio_scan_cache_needs_refresh({cache})" in body
    assert f"opendir({directory})" in body
    assert f"gpio_scan_cache_publish(scan_status, 0, &{cache})" in body
    assert body.index("errno = 0;") < body.index("while ((dirp = readdir(dp)) != NULL)")
    read_status = body.index("scan_status = errno;")
    close_call = body.index("closedir(dp)", read_status)
    publish = body.index(
        f"gpio_scan_cache_publish(scan_status, {mask}, &{cache})",
        close_call,
    )
    assert read_status < close_call < publish
    assert "return 0;" in body[publish:]

led_discovery = function_body("gpio_scan_led_devices(void *context, int *discovered_mask)")
assert "opendir(leds_dir)" in led_discovery
assert led_discovery.index("errno = 0;") < led_discovery.index("while ((dirp = readdir(dp)) != NULL)")
assert "scan_status = errno;" in led_discovery and "closedir(dp)" in led_discovery
assert "if (scan_status != 0)" in led_discovery
led_status = function_body("search_gpio_led_status(int *mask)")
assert "gpio_scan_cache_read_status(" in led_status and "gpio_scan_led_devices" in led_status
assert "errno = status;" in led_status and "errno = saved_errno;" in led_status
legacy_led = function_body("search_gpio_led(void)")
assert "search_gpio_led_status(&leds)" in legacy_led and "return 0;" in legacy_led
policy = (ROOT / "trunk/user/shared/src/gpio_scan_cache_policy.h").read_text()
test = (ROOT / "trunk/user/shared/tests/gpio_scan_cache_policy.c").read_text()
assert "gpio_scan_cache_read_status(" in policy
for marker in ("test_checked_scan_returns_failure_and_retries",
               "test_checked_scan_caches_empty_success",
               "test_checked_scan_normalizes_negative_failure",
               "test_checked_scan_rejects_null_arguments"):
    assert marker in test
print("GPIO device scan cache retries failures and exposes checked LED status: PASS")
