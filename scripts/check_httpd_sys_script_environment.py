#!/usr/bin/env python3
"""Reject a borrowed stack buffer in HTTPD's privileged syscmd environment."""

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "trunk/user/httpd/src/web_ex.c"

source = SOURCE.read_text(encoding="utf-8")
start = source.index('if (strcmp(name,"syscmd.sh")==0)')
end = source.index('else if (strcmp(name, "syslog.sh")==0)', start)
branch = source[start:end]

setenv_call = 'setenv("PATH", SYS_EXEC_PATH_OPT, 1)'
assert setenv_call in branch
assert "putenv(" not in branch
assert "char path_env[" not in branch
assert branch.index(setenv_call) < branch.index("doSystem(")

failure = branch[branch.index("if (setenv("):branch.index("doSystem(")]
for token in (
    "int path_errno = errno;",
    "SystemCmd[0] = '\\0';",
    "syslog(LOG_WARNING,",
    "return;",
):
    assert token in failure, token

print("HTTPD syscmd PATH uses copied environment storage and fails closed: PASS")
