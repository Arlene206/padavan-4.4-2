#!/usr/bin/env python3
"""Exercise RAS dial-number and APN consumers with the real COMGT interpreter."""

from __future__ import annotations

import os
import pty
import re
import select
import subprocess
import sys
import tempfile
import time
import tty
from pathlib import Path

ROOT = Path(__file__).resolve().parents[4]
DEVICE_DIR = ROOT / "trunk/user/comgt-0.32/scripts/devices"
UI_PATH = ROOT / "trunk/user/www/n56u_ribbon_fixed/Advanced_Modem_others.asp"
ISP_JS_PATH = ROOT / "trunk/user/www/n56u_ribbon_fixed/modem_isp.js"

CONSUMERS = {
    "Generic_conn.scr": ("error", "ATD"),
    "EVDO_conn.scr": ("error", "ATD"),
    "td_conn.scr": ("error", "ATD"),
    "verizon_conn.scr": ("error", "ATD"),
    "rogers_conn.scr": ("dialerror", "ATD"),
    "t0_conn.scr": ("error", "ATDT"),
}

APN_CONSUMERS = {
    "Generic_conn.scr": ("apnerror", 'AT+CGDCONT=1,', 'AT+CGDCONT=1,"IP","', True),
    "td_conn.scr": ("apnerror", 'AT+CGDCONT=1,', 'AT+CGDCONT=1,"IP","', True),
    "t0_conn.scr": ("error", 'AT+CGDCONT=1,', 'AT+CGDCONT=1,"IP","', True),
    "Sierra_conn.scr": ("apnerror", 'AT+CGDCONT=3,', 'AT+CGDCONT=3,"IP","', False),
    "NCM_conn.scr": ("apnerror", 'AT\\^NDISDUP=1,1,', 'AT^NDISDUP=1,1,"', False),
}


def require(condition: bool, message: str) -> None:
    if not condition:
        raise AssertionError(message)


def valid_dial_number(value: str) -> bool:
    return re.fullmatch(r"[0-9*#]{1,32}", value) is not None


def valid_apn(value: str) -> bool:
    return re.fullmatch(r"[A-Za-z0-9.-]{0,32}", value) is not None


def check_source_contracts() -> None:
    expected_prefix = [
        'let $x=$rpipe("nvram get modem_dialnum")',
        "let a=len($x)",
    ]
    expected_common = [
        "let c=0",
        ":dcheck",
        "let $c=$mid($x,c,1)",
        'if $c<"0" goto dspec',
        'if $c>"9" goto dspec',
        "goto dok",
        ":dspec",
        'if $c<>"*" goto dhash',
        "goto dok",
        ":dhash",
    ]
    expected_end = [
        ":dok",
        "inc c",
        "if c<a goto dcheck",
    ]

    for filename, (error_label, dial_prefix) in CONSUMERS.items():
        source = (DEVICE_DIR / filename).read_text()
        lines = [line.strip() for line in source.splitlines() if line.strip()]
        read_line = expected_prefix[0]
        require(lines.count(read_line) == 1,
                f"{filename}: expected one NVRAM dial-number read")
        start = lines.index(read_line)
        expected = expected_prefix + [
            f"if a=0 goto {error_label}",
            f"if a>32 goto {error_label}",
        ] + expected_common + [
            f'if $c<>"#" goto {error_label}',
        ] + expected_end
        require(lines[start:start + len(expected)] == expected,
                f"{filename}: dial-number length/character gate is missing or reordered")

        expected_send = f'send "{dial_prefix}"+$x+"^m"'
        require(start + len(expected) < len(lines) and
                lines[start + len(expected)] == expected_send,
                f"{filename}: ATD/ATDT must occur only after the full validation loop")
        require(sum(line.startswith('send "ATD') for line in lines) == 1,
                f"{filename}: unexpected additional dynamic ATD command")
        if error_label == "dialerror":
            require(re.search(r"(?m)^:dialerror\s*$", source) is not None,
                    f"{filename}: expected dialerror failure path")
        else:
            require(re.search(r"(?m)^:error\s*$", source) is not None,
                    f"{filename}: expected error/hang-up failure path")

    for filename, (error_label, source_fragment, command_fragment, required) in APN_CONSUMERS.items():
        source = (DEVICE_DIR / filename).read_text()
        lines = [line.strip() for line in source.splitlines() if line.strip()]
        read_line = 'let $x=$rpipe("nvram get modem_apn")'
        require(lines.count(read_line) == 1,
                f"{filename}: expected one NVRAM APN read")
        start = lines.index(read_line)
        require("let a=len($x)" in lines[start + 1:start + 5],
                f"{filename}: APN length must be computed before use")
        require(f"if a>32 goto {error_label}" in lines[start + 1:start + 7],
                f"{filename}: APN length must be capped at 32")
        if required:
            require(f"if a=0 goto {error_label}" in lines[start + 1:start + 7],
                    f"{filename}: existing required APN behavior must be preserved")
        else:
            require("if a=0 goto apnvalid" in lines[start + 1:start + 7],
                    f"{filename}: optional empty APNs must bypass the character loop")
        gate = [
            "let c=0", ":apnchk", "let $c=$mid($x,c,1)",
            'if $c<"0" goto apnalpha', 'if $c>"9" goto apnalpha',
            "goto apnvalid", ":apnalpha",
            'if $c<"A" goto apnlower', 'if $c>"Z" goto apnlower',
            "goto apnvalid", ":apnlower",
            'if $c<"a" goto apnsep', 'if $c>"z" goto apnsep',
            "goto apnvalid", ":apnsep",
            'if $c<>"." goto apndash', "goto apnvalid",
            ":apndash", f'if $c<>"-" goto {error_label}',
            ":apnvalid", "inc c", "if c<a goto apnchk",
        ]
        gate_start = lines.index("let c=0", start + 1)
        for offset, expected in enumerate(gate):
            require(gate_start + offset < len(lines) and
                    lines[gate_start + offset] == expected,
                    f"{filename}: APN character gate is missing or reordered at {expected!r}")
        send_index = next((i for i in range(gate_start + len(gate), len(lines))
                           if lines[i].startswith('send "AT+CGDCONT') or
                              lines[i].startswith('send "AT\\^NDISDUP')), -1)
        require(send_index == gate_start + len(gate),
                f"{filename}: modem command must follow complete APN validation")
        require(source_fragment in lines[send_index],
                f"{filename}: expected APN command consumer not found")

    ui = UI_PATH.read_text()
    input_match = re.search(
        r'<input\b(?=[^>]*\bname="modem_dialnum")[^>]*>', ui
    )
    require(input_match is not None and 'maxlength="32"' in input_match.group(0),
            "modem_dialnum UI input must cap the entered length at 32")
    valid_form_start = ui.index("function validForm(){")
    valid_form_end = ui.index("function done_validating", valid_form_start)
    valid_form = ui[valid_form_start:valid_form_end]
    require('document.form.modem_type.value != "3"' in valid_form and
            '!/^[0-9*#]{1,32}$/.test(document.form.modem_dialnum.value)' in valid_form,
            "RAS UI validation must match the runtime dial-number alphabet and bound")

    require('!/^[A-Za-z0-9.-]{0,32}$/.test(document.form.modem_apn.value)' in valid_form,
            "APN UI validation must match the runtime APN alphabet and bound")
    apn_input = re.search(r'<input\b(?=[^>]*\bname="modem_apn")[^>]*>', ui)
    require(apn_input is not None and 'maxlength="32"' in apn_input.group(0),
            "modem_apn UI input must retain its 32-character bound")

    presets = ISP_JS_PATH.read_text()
    arrays = re.findall(r"diallist\s*=\s*new Array\((.*?)\)", presets, flags=re.DOTALL)
    require(bool(arrays), "could not find ISP dial-number preset arrays")
    for array in arrays:
        for value in re.findall(r'"([^"]*)"', array):
            require(value == "" or valid_dial_number(value),
                    f"existing ISP preset is outside the supported dial-number grammar: {value!r}")

    apn_arrays = re.findall(r"apnlist\s*=\s*new Array\((.*?)\)", presets, flags=re.DOTALL)
    require(bool(apn_arrays), "could not find ISP APN preset arrays")
    for array in apn_arrays:
        for value in re.findall(r'"([^"]*)"', array):
            require(valid_apn(value),
                    f"existing ISP APN preset is outside the supported APN grammar: {value!r}")

    for value in ("*99#", "*99***1#", "#777", "359891000", "9" * 32):
        require(valid_dial_number(value), f"valid dial-number fixture rejected: {value!r}")
    for value in ("", "9" * 33, "*99#\rATZ", "*99#;ATZ", "+*99#", "123 45", "12A45"):
        require(not valid_dial_number(value), f"unsafe dial-number fixture accepted: {value!r}")


    for value in ("internet", "internet.t-mobile.cz", "PPBUNDLE.INTERNET",
                  "sp-services", "a" * 32, ""):
        require(valid_apn(value), f"valid APN fixture rejected: {value!r}")
    for value in ("a" * 33, 'internet"ATZ', "internet\rATZ", "internet;ATZ",
                  "internet,ATZ", "internet ATZ", "bad_apn", "internet/evil"):
        require(not valid_apn(value), f"unsafe APN fixture accepted: {value!r}")


def response_for(command: str, script_path: Path) -> bytes:
    if command.startswith("AT+CPIN?"):
        return b"\r\nREADY\r\n"
    if command.startswith("ATD"):
        if script_path.name == "rogers_conn.scr":
            return b"\r\nCONNECT HSDPA 7.2\r\n"
        return b"\r\nCONNECT\r\n"
    if command == "ATH":
        return b""
    return b"\r\nOK\r\n"


def run_comgt(binary: Path, script_path: Path, dial_number: str, apn: str = "internet"):
    with tempfile.TemporaryDirectory(prefix="comgt-dial-number-") as directory:
        temp = Path(directory)
        nvram = temp / "nvram"
        nvram.write_text(
            "#!/bin/sh\n"
            'case "$2" in\n'
            '  modem_apn) printf "%s\\n" "$TEST_MODEM_APN" ;;\n'
            '  modem_dialnum) printf "%s\\n" "$TEST_MODEM_DIAL_NUMBER" ;;\n'
            "  *) exit 0 ;;\n"
            "esac\n"
        )
        nvram.chmod(0o755)
        logger = temp / "logger"
        logger.write_text("#!/bin/sh\nexit 0\n")
        logger.chmod(0o755)

        master_fd, slave_fd = pty.openpty()
        slave_path = os.ttyname(slave_fd)
        env = os.environ.copy()
        env["PATH"] = str(temp) + os.pathsep + os.defpath
        env["TEST_MODEM_DIAL_NUMBER"] = dial_number
        env["TEST_MODEM_APN"] = apn
        # COMGT opens the tty with O_EXCL. Configure a raw, no-echo modem
        # endpoint, then release openpty's temporary slave descriptor before
        # launching COMGT so the harness does not compete for the tty.
        tty.setraw(slave_fd)
        os.close(slave_fd)
        process = subprocess.Popen(
            [str(binary), "-s", "-d", slave_path, str(script_path)],
            stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            env=env,
            close_fds=True,
        )
        pending = bytearray()
        commands = []
        deadline = time.monotonic() + 20.0
        timed_out = False

        def consume(send_replies: bool) -> None:
            while b"\r" in pending:
                raw, _, remainder = pending.partition(b"\r")
                pending[:] = remainder
                command = raw.decode("latin-1", errors="replace").strip()
                if not command:
                    continue
                commands.append(command)
                reply = response_for(command, script_path) if send_replies else b""
                if reply:
                    os.write(master_fd, reply)

        try:
            while process.poll() is None:
                if time.monotonic() >= deadline:
                    timed_out = True
                    break
                readable, _, _ = select.select([master_fd], [], [], 0.05)
                if not readable:
                    continue
                try:
                    data = os.read(master_fd, 4096)
                except OSError:
                    if process.poll() is not None:
                        break
                    # A PTY master reports EIO while no process has opened
                    # its slave side yet. Avoid a busy loop during that gap.
                    time.sleep(0.01)
                    continue
                if not data:
                    continue
                pending.extend(data)
                consume(True)

            if timed_out:
                process.kill()
            try:
                output = process.communicate(timeout=2.0)[0].decode(
                    "utf-8", errors="replace"
                )
            except subprocess.TimeoutExpired:
                timed_out = True
                process.kill()
                output = process.communicate()[0].decode(
                    "utf-8", errors="replace"
                )

            for _ in range(4):
                readable, _, _ = select.select([master_fd], [], [], 0)
                if not readable:
                    break
                try:
                    data = os.read(master_fd, 4096)
                except OSError:
                    break
                if not data:
                    break
                pending.extend(data)
                consume(False)
        finally:
            os.close(master_fd)

        require(not timed_out,
                f"{script_path.name}: pseudo-modem timed out; output={output!r}")
        return process.returncode, commands, output


def check_runtime(binary: Path) -> None:
    require(binary.is_file(), f"COMGT executable does not exist: {binary}")

    for filename, (_, dial_prefix) in CONSUMERS.items():
        script_path = DEVICE_DIR / filename
        status, commands, output = run_comgt(binary, script_path, "*99#")
        expected = f"{dial_prefix}*99#"
        require(status == 0 and expected in commands,
                f"{filename}: valid preset did not reach modem; "
                f"status={status}, commands={commands[-20:]}, output={output[-2000:]!r}")

        status, commands, output = run_comgt(
            binary, script_path, "*99#\rATZ"
        )
        require(status != 0 and
                not any(command.startswith("ATD") for command in commands) and
                "ATH" in commands,
                f"{filename}: command-injection dial number reached modem or was not rejected; "
                f"status={status}, commands={commands[-20:]}, output={output[-2000:]!r}")

    for invalid in ("", "9" * 33, "*99#;ATZ", "+*99#", "123 45", "12A45"):
        status, commands, output = run_comgt(
            binary, DEVICE_DIR / "Generic_conn.scr", invalid
        )
        require(status != 0 and
                not any(command.startswith("ATD") for command in commands) and
                "ATH" in commands,
                f"Generic_conn.scr accepted invalid dial number {invalid!r}; "
                f"status={status}, commands={commands}, output={output!r}")

    maximum = "9" * 32
    status, commands, output = run_comgt(
        binary, DEVICE_DIR / "rogers_conn.scr", maximum
    )
    require(status == 0 and f"ATD{maximum}" in commands,
            f"32-character dial number must remain accepted; "
            f"status={status}, commands={commands}, output={output!r}")


    for filename, (error_label, source_fragment, command_fragment, required) in APN_CONSUMERS.items():
        script_path = DEVICE_DIR / filename
        status, commands, output = run_comgt(binary, script_path, "*99#", "internet")
        require(status == 0 and any(command_fragment in command for command in commands),
                f"{filename}: valid APN did not reach modem; "
                f"status={status}, commands={commands[-20:]}, output={output[-2000:]!r}")

        status, commands, output = run_comgt(
            binary, script_path, "*99#", "internet\rATZ"
        )
        require(status != 0 and
                not any("CGDCONT=" in command or "NDISDUP=" in command for command in commands),
                f"{filename}: injected APN reached modem; "
                f"status={status}, commands={commands[-20:]}, output={output[-2000:]!r}")

    for filename, command_fragment in (
        ("Sierra_conn.scr", 'AT+CGDCONT=3,"IP","'),
        ("NCM_conn.scr", 'AT^NDISDUP=1,1,"'),
    ):
        status, commands, output = run_comgt(binary, DEVICE_DIR / filename, "*99#", "")
        require(status == 0 and any(command_fragment in command for command in commands),
                f"{filename}: optional empty APN behavior changed; "
                f"status={status}, commands={commands[-20:]}, output={output[-2000:]!r}")

    maximum_apn = "a" * 32
    status, commands, output = run_comgt(
        binary, DEVICE_DIR / "Generic_conn.scr", "*99#", maximum_apn
    )
    require(status == 0 and any(maximum_apn in command for command in commands),
            f"32-character APN must remain accepted; "
            f"status={status}, commands={commands[-20:]}, output={output[-2000:]!r}")

    status, commands, output = run_comgt(
        binary, DEVICE_DIR / "NCM_conn.scr", "*99#", "a" * 33
    )
    require(status != 0 and not any("NDISDUP=" in command for command in commands),
            f"33-character APN must be rejected before NDISDUP; "
            f"status={status}, commands={commands[-20:]}, output={output[-2000:]!r}")


def main() -> None:
    if len(sys.argv) != 2:
        raise SystemExit(
            "usage: comgt_dial_number_policy_test.py /path/to/comgt"
        )
    check_source_contracts()
    check_runtime(Path(sys.argv[1]).resolve())
    print(
        "COMGT dial-number and APN source contracts plus pseudo-modem "
        "consumer regressions: PASS"
    )


if __name__ == "__main__":
    main()
