#!/usr/bin/env python3
from pathlib import Path

root = Path(__file__).resolve().parents[1]
makefile = (root / "trunk/user/nfs-utils/Makefile").read_text()
helper = (root / "trunk/user/nfs-utils/verify_source.sh").read_text()
workflow = (root / ".github/workflows/nfs-utils-source-integrity.yml").read_text()

expected = "60dfcd94a9f3d72a12bc7058d811787ec87a6d593d70da2123faf9aad3d7a1df"
assert "SRC_URL=https://www.kernel.org/pub/linux/utils/nfs-utils/2.6.1/" in makefile
assert "SRC_SHA256=" + expected in makefile
assert '$(THISDIR)/verify_source.sh "$(SRC_NAME).tar.xz" "$(SRC_URL)" "$(SRC_SHA256)"' in makefile
assert "--no-check-certificate" not in makefile
assert "all: download_test extract_test config_test" in makefile
assert "https://*)" in helper
assert "sha256sum -c -" in helper
assert helper.index("sha256sum -c -") < helper.index('mv -fT "$tmp" "$archive"')
assert 'rm -f "$archive"' not in helper
assert 'mv -fT "$tmp" "$archive"' in helper
assert "[ -L \"$archive\" ]" in helper
assert "[ ! -f \"$archive\" ]" in helper
assert "mktemp" in helper and "wget -t5 --timeout=20" in helper
assert "verify_source.sh" in workflow
assert "verify_nfs_source_download.sh" in workflow
print("NFS-utils pinned source integrity contract: PASS")
