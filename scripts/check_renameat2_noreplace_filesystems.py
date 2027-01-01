#!/usr/bin/env python3
"""Guard atomic renameat2(RENAME_NOREPLACE) support on router writable filesystems."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parent.parent


def read(path: str) -> str:
    try:
        return (ROOT / path).read_text(encoding="utf-8")
    except OSError as exc:
        raise SystemExit(f"cannot read {path}: {exc}") from exc


def require(condition: bool, message: str) -> None:
    if not condition:
        raise SystemExit(f"RENAME_NOREPLACE filesystem contract failed: {message}")


def check_legacy_adapter(path: str, adapter: str, delegate: str) -> None:
    source = read(path)
    match = re.search(
        r"static int " + re.escape(adapter) + r"\s*\([^)]*\)\s*\{(?P<body>.*?)\n\}",
        source,
        re.S,
    )
    require(match is not None, f"{path} defines {adapter}")
    body = match.group("body")
    require("flags & ~RENAME_NOREPLACE" in body, f"{adapter} rejects unsupported rename flags")
    require(f"return {delegate}(" in body, f"{adapter} delegates to the legacy operation")
    require(re.search(r"\.rename2\s*=\s*" + re.escape(adapter) + r"\s*,", source) is not None,
            f"{path} registers {adapter} as rename2")


vfs = read("trunk/linux-4.4.x/fs/namei.c")
syscall_start = vfs.find("SYSCALL_DEFINE5(renameat2")
lock_at = vfs.find("trap = lock_rename(", syscall_start)
no_replace_at = vfs.find(
    "if ((flags & RENAME_NOREPLACE) && d_is_positive(new_dentry))", syscall_start
)
rename_call_at = vfs.find("vfs_rename2(old_path.mnt", syscall_start)
require(syscall_start >= 0 and lock_at > syscall_start,
        "renameat2 serializes destination lookup with lock_rename")
require(no_replace_at > lock_at and rename_call_at > no_replace_at,
        "VFS rejects an existing destination before calling the filesystem rename op")

jffs2 = read("trunk/linux-4.4.x/fs/jffs2/dir.c")
jffs_rename = jffs2[jffs2.find("static int jffs2_rename (struct inode *old_dir_i"):]
require("RENAME_NOREPLACE" in jffs_rename,
        "JFFS2 accepts the VFS-checked no-replace flag")
require(re.search(r"\.rename2\s*=\s*jffs2_rename\s*,", jffs2) is not None,
        "JFFS2 registers its rename2 implementation")

for path, adapter, delegate in (
    ("trunk/linux-4.4.x/fs/ubifs/dir.c", "ubifs_rename2", "ubifs_rename"),
    ("trunk/linux-4.4.x/fs/ext2/namei.c", "ext2_rename2", "ext2_rename"),
    ("trunk/linux-4.4.x/fs/fat/namei_vfat.c", "vfat_rename2", "vfat_rename"),
    ("trunk/linux-4.4.x/fs/yaffs2/yaffs_vfs.c", "yaffs_rename2", "yaffs_rename"),
):
    check_legacy_adapter(path, adapter, delegate)

print("RENAME_NOREPLACE VFS/JFFS2/UBIFS/ext2/VFAT/YAFFS2 compatibility: PASS")
