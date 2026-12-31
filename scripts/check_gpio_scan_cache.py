#!/usr/bin/env python3
"""Check that GPIO sysfs/device-tree discovery retries transient scan failures."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "trunk/user/shared/src/gpioutils.c").read_text()


def function_body(name):
    start = SOURCE.index(f"{name}(void)")
    opening = SOURCE.index("{", start)
    depth = 0
    for index in range(opening, len(SOURCE)):
        if SOURCE[index] == "{":
            depth += 1
        elif SOURCE[index] == "}":
            depth -= 1
            if depth == 0:
                return SOURCE[opening : index + 1]
    raise AssertionError(f"unterminated {name}()")


for name, cache, directory, mask in (
    ("search_gpio_led", "leds", "leds_dir", "found_leds"),
    ("search_gpio_btn", "btns", "dts_dir", "found_btns"),
):
    body = function_body(name)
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

print("GPIO device scan cache retries failed opens and incomplete reads: PASS")
