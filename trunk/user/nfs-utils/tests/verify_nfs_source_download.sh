#!/bin/sh
set -eu

helper="$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)/verify_source.sh"
tmp_root=$(mktemp -d)
cleanup() {
    rm -rf "$tmp_root"
}
trap cleanup 0
trap 'exit 1' HUP INT TERM

mkdir "$tmp_root/bin"
printf 'trusted nfs-utils test archive\n' > "$tmp_root/trusted.tar.xz"
expected=$(sha256sum "$tmp_root/trusted.tar.xz" | awk '{print $1}')
calls="$tmp_root/wget.calls"
export WGET_FIXTURE="$tmp_root/trusted.tar.xz"
export WGET_CALLS="$calls"

cat > "$tmp_root/bin/wget" <<'EOF'
#!/bin/sh
set -eu
output=
while [ "$#" -gt 0 ]; do
    case "$1" in
        -O)
            output=$2
            shift 2
            ;;
        *)
            shift
            ;;
    esac
done
[ -n "$output" ]
printf 'called\n' >> "$WGET_CALLS"
cp "$WGET_FIXTURE" "$output"
EOF
chmod 700 "$tmp_root/bin/wget"
PATH="$tmp_root/bin:$PATH"
export PATH

# A valid cached source must be checked and reused without network access.
cp "$WGET_FIXTURE" "$tmp_root/cached.tar.xz"
"$helper" "$tmp_root/cached.tar.xz" https://example.invalid/nfs.tar.xz "$expected"
[ ! -e "$calls" ]

# A corrupt cached archive is replaced only by the digest-pinned download.
printf 'corrupt cache\n' > "$tmp_root/cached.tar.xz"
"$helper" "$tmp_root/cached.tar.xz" https://example.invalid/nfs.tar.xz "$expected"
cmp "$WGET_FIXTURE" "$tmp_root/cached.tar.xz"
[ "$(wc -l < "$calls")" -eq 1 ]

# A mismatching download must fail and leave the existing cache untouched.
printf 'keep prior archive\n' > "$tmp_root/cached.tar.xz"
if "$helper" "$tmp_root/cached.tar.xz" https://example.invalid/nfs.tar.xz \
    0000000000000000000000000000000000000000000000000000000000000000; then
    echo "mismatched download unexpectedly accepted" >&2
    exit 1
fi
[ "$(cat "$tmp_root/cached.tar.xz")" = "keep prior archive" ]
[ -z "$(find "$tmp_root" -name 'cached.tar.xz.tmp.*' -print -quit)" ]

# A failed atomic replacement must retain the previous archive and clean its stage file.
mkdir "$tmp_root/fail-mv-bin"
cat > "$tmp_root/fail-mv-bin/mv" <<'EOF'
#!/bin/sh
exit 1
EOF
chmod 700 "$tmp_root/fail-mv-bin/mv"
printf 'preserve on rename failure\n' > "$tmp_root/move-failure.tar.xz"
if PATH="$tmp_root/fail-mv-bin:$PATH" "$helper" \
    "$tmp_root/move-failure.tar.xz" https://example.invalid/nfs.tar.xz "$expected"; then
    echo "failed archive replacement unexpectedly accepted" >&2
    exit 1
fi
[ "$(cat "$tmp_root/move-failure.tar.xz")" = "preserve on rename failure" ]
[ -z "$(find "$tmp_root" -name 'move-failure.tar.xz.tmp.*' -print -quit)" ]

# A symlink cache path must be replaced without modifying its target.
printf 'victim contents\n' > "$tmp_root/victim"
ln -s "$tmp_root/victim" "$tmp_root/linked.tar.xz"
"$helper" "$tmp_root/linked.tar.xz" https://example.invalid/nfs.tar.xz "$expected"
[ ! -L "$tmp_root/linked.tar.xz" ]
cmp "$WGET_FIXTURE" "$tmp_root/linked.tar.xz"
[ "$(cat "$tmp_root/victim")" = "victim contents" ]

# Special files are rejected rather than followed, blocked on, or replaced.
mkdir "$tmp_root/not-archive"
if "$helper" "$tmp_root/not-archive" https://example.invalid/nfs.tar.xz "$expected"; then
    echo "directory archive path unexpectedly accepted" >&2
    exit 1
fi
[ -d "$tmp_root/not-archive" ]

echo "NFS-utils source archive download/integrity regression: PASS"
