#!/usr/bin/env python3
"""Verify Samba rename propagation hashes the destination without local FSPs."""

import subprocess
import tempfile
from pathlib import Path


PATCH = Path(
    "trunk/user/samba36/patches/"
    "507-fix-uninitialized-smbd-rename-name-hash.patch"
)
OLD_DECL = "\tuint32_t new_name_hash;"
CONTEXT = [
    "\tfiles_struct *fsp;",
    "\tbool did_rename = False;",
    "\tNTSTATUS status;",
    OLD_DECL,
]
INSERTED = [
    "\tuint32_t new_name_hash;",
    "",
    "\t/* Compute the destination hash even when this smbd has no open FSP. */",
    "\tstatus = file_name_hash(conn, smb_fname_str_dbg(smb_fname_dst),",
    "\t\t\t\t&new_name_hash);",
    "\tif (!NT_STATUS_IS_OK(status)) {",
    "\t\tDEBUG(0, (\"rename_open_files: file_name_hash failed\\n\"));",
    "\t\treturn;",
    "\t}",
]
TRAILING = [
    "",
    "for(fsp = file_find_di_first(conn->sconn, lck->id); fsp;",
    "    fsp = file_find_di_next(fsp)) {",
]
FOLLOWING = [
    "\t\t/* local file-handle scan */",
    "\t}",
    "",
    "\t/* The hash is also propagated to matching remote share entries. */",
    "\trename_share_filename(conn->sconn->msg_ctx, lck, conn->connectpath,",
    "\t\t\t      orig_name_hash, new_name_hash,",
    "\t\t\t      smb_fname_dst);",
]


def validate_patch(patch_text: str) -> None:
    lines = patch_text.splitlines()
    assert lines[:3] == [
        "--- a/source3/smbd/reply.c",
        "+++ b/source3/smbd/reply.c",
        "@@ -5828,7 +5828,15 @@",
    ]
    expected = [
        " " + CONTEXT[0],
        " " + CONTEXT[1],
        " " + CONTEXT[2],
        "-" + OLD_DECL,
    ] + ["+" + line for line in INSERTED] + [" " + line for line in TRAILING]
    assert lines[3:] == expected


def verify_patch_applies(patch_text: str) -> None:
    # The trailing context pins the hunk to the real declaration-to-loop boundary.
    with tempfile.TemporaryDirectory(prefix="samba-rename-name-hash-") as tmp:
        root = Path(tmp)
        source = root / "source3/smbd/reply.c"
        source.parent.mkdir(parents=True)
        fixture = (
            ["/* unrelated source context */"] * 5827
            + CONTEXT
            + TRAILING
            + FOLLOWING
        )
        source.write_text("\n".join(fixture) + "\n", encoding="utf-8")

        dry_run = subprocess.run(
            ["patch", "--dry-run", "--batch", "-p1"],
            input=patch_text,
            text=True,
            cwd=root,
            capture_output=True,
            check=False,
        )
        assert dry_run.returncode == 0, dry_run.stdout + dry_run.stderr

        applied = subprocess.run(
            ["patch", "--batch", "-p1"],
            input=patch_text,
            text=True,
            cwd=root,
            capture_output=True,
            check=False,
        )
        assert applied.returncode == 0, applied.stdout + applied.stderr

        result = source.read_text(encoding="utf-8").splitlines()
        start = result.index(CONTEXT[0])
        loop = result.index(TRAILING[1])
        rename_call = result.index(FOLLOWING[4])
        hash_call = result.index(INSERTED[3])
        assert result[start + 3:start + 3 + len(INSERTED)] == INSERTED
        assert hash_call < loop < rename_call, (
            "destination hash must be computed outside and before the local FSP scan"
        )
        assert "new_name_hash = 0" not in result
        assert result[rename_call + 1].strip().endswith("new_name_hash,")


def main() -> None:
    patch_text = PATCH.read_text(encoding="utf-8")
    validate_patch(patch_text)
    verify_patch_applies(patch_text)
    print("Samba remote rename hash propagation without local FSPs: PASS")


if __name__ == "__main__":
    main()
