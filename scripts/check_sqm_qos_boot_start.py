#!/usr/bin/env python3
"""Guard the RC boot-to-SQM shaping integration."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def region(source: str, start: str, end: str) -> str:
    begin = source.find(start)
    if begin < 0:
        raise AssertionError(f"missing source marker: {start}")
    finish = source.find(end, begin + len(start))
    if finish < 0:
        raise AssertionError(f"missing source marker: {end}")
    return source[begin:finish]


def main() -> None:
    source = (ROOT / "trunk/user/rc/src/services.c").read_text()
    boot = region(source, "start_services_once(int is_ap_mode)",
                  "\\nint\\nstop_services(int stopall)")
    wrapper = region(source, "int start_sqm(void){",
                     "\\nint restart_sqm(void){")

    assert "#if defined(APP_SQM)" in boot
    assert "int sqm_start_status = start_sqm();" in boot
    assert '"SQM boot startup failed (status=%d)"' in boot
    assert "start_status, sqm_start_status" in boot
    assert "rc_first_service_start_status(" in boot
    assert '"SQM", "sqm_enable", &sqm_mode' in wrapper
    assert "if (config_status != 0)" in wrapper
    assert "if (sqm_mode != 1)" in wrapper
    assert 'return eval("/usr/lib/sqm/run.sh");' in wrapper
    print("SQM normal-boot integration source contract: PASS")


if __name__ == "__main__":
    main()
