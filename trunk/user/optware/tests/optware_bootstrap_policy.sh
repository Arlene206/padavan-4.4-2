#!/bin/sh
set -eu

if [ -n "${OPTWARE_TEST_TMPDIR:-}" ]; then
    test_dir=$OPTWARE_TEST_TMPDIR
    [ -d "$test_dir" ] && [ ! -L "$test_dir" ] || {
        echo "Entware bootstrap test directory is missing or unsafe: $test_dir" >&2
        exit 1
    }
else
    test_dir=$(mktemp -d /tmp/optware-bootstrap-test.XXXXXX)
fi
stage_prefix=/tmp/entware-bootstrap
# Host sandbox creation is complete. Production firmware has no mktemp applet.
mktemp()
{
    echo "unexpected mktemp use in Entware bootstrap regression" >&2
    return 127
}
OPTWARE_TEST_STAGE_ATTEMPTS="$test_dir/stage-attempts"
OPTWARE_TEST_FAIL_FIRST_STAGE=0
OPTWARE_TEST_FAIL_ALL_STAGES=0
: > "$OPTWARE_TEST_STAGE_ATTEMPTS"
mkdir()
{
    for optware_test_arg do
        case "$optware_test_arg" in
            "$stage_prefix".stage.*)
                printf '%s\n' "$optware_test_arg" >> "$OPTWARE_TEST_STAGE_ATTEMPTS" || return 1
                if [ "$OPTWARE_TEST_FAIL_ALL_STAGES" -ne 0 ] ||
                   { [ "$OPTWARE_TEST_FAIL_FIRST_STAGE" -ne 0 ] &&
                     [ "$(wc -l < "$OPTWARE_TEST_STAGE_ATTEMPTS")" -eq 1 ]; }; then
                    return 1
                fi
                ;;
        esac
    done
    command mkdir "$@"
}

cleanup_test()
{
    if [ -n "${stage_dir:-}" ]; then rm -rf "$stage_dir"; fi
    if [ -f "$OPTWARE_TEST_STAGE_ATTEMPTS" ]; then
        while IFS= read -r attempted_stage; do
            case "$attempted_stage" in
                "$stage_prefix".stage.*) rm -rf "$attempted_stage" ;;
            esac
        done < "$OPTWARE_TEST_STAGE_ATTEMPTS"
    fi
    rm -rf "$test_dir"
}
trap cleanup_test 0
trap 'exit 1' HUP INT TERM
. "$(dirname "$0")/../optware_bootstrap_policy.sh"

# The private stage allocator retries collisions, keeps mode 0700 and cleans up.
: > "$OPTWARE_TEST_STAGE_ATTEMPTS"
OPTWARE_TEST_FAIL_FIRST_STAGE=1
stage_dir=$(optware_bootstrap_create_stage_dir "$stage_prefix")
OPTWARE_TEST_FAIL_FIRST_STAGE=0
[ "$(wc -l < "$OPTWARE_TEST_STAGE_ATTEMPTS")" -eq 2 ]
[ -d "$stage_dir" ] && [ ! -L "$stage_dir" ]
case "$stage_dir" in
    "$stage_prefix.stage.$$".*) ;;
    *)
        echo "Entware private stage name is not unique to this process: $stage_dir" >&2
        exit 1
        ;;
esac
[ "$(stat -c %a "$stage_dir")" = 700 ]
optware_bootstrap_cleanup_stage_dir "$stage_dir"
[ ! -e "$stage_dir" ]

# Exhaustion must stop after sixteen mkdir attempts without leaving a stage.
: > "$OPTWARE_TEST_STAGE_ATTEMPTS"
OPTWARE_TEST_FAIL_ALL_STAGES=1
if optware_bootstrap_create_stage_dir "$stage_prefix"; then
    echo "Entware bootstrap accepted exhausted private staging allocation" >&2
    exit 1
fi
OPTWARE_TEST_FAIL_ALL_STAGES=0
[ "$(wc -l < "$OPTWARE_TEST_STAGE_ATTEMPTS")" -eq 16 ]
while IFS= read -r attempted_stage; do
    [ ! -e "$attempted_stage" ]
done < "$OPTWARE_TEST_STAGE_ATTEMPTS"
if optware_bootstrap_create_stage_dir "$test_dir/entware-bootstrap"; then
    echo "Entware bootstrap accepted a staging parent outside /tmp" >&2
    exit 1
fi
untrusted_stage="$test_dir/entware-bootstrap.stage.untrusted"
command mkdir "$untrusted_stage"
if optware_bootstrap_cleanup_stage_dir "$untrusted_stage"; then
    echo "Entware bootstrap cleanup accepted a stage outside /tmp" >&2
    exit 1
fi
[ -d "$untrusted_stage" ]
rm -rf "$untrusted_stage"
if optware_bootstrap_cleanup_stage_dir "$test_dir/untrusted"; then
    echo "Entware bootstrap cleanup accepted an untrusted stage name" >&2
    exit 1
fi
echo "Entware private staging uses bounded BusyBox mkdir with mktemp unavailable: PASS"


source_installer="$test_dir/generic.raw"
patched_installer="$test_dir/generic.sh"
cat > "$source_installer" <<'EOF'
#!/bin/sh
TYPE='alternative'
ARCH=mipselsf-k3.4
URL=http://bin.entware.net/${ARCH}/installer
wget $URL/opkg -O /opt/bin/opkg
chmod 755 /opt/bin/opkg
wget $URL/opkg.conf -O /opt/etc/opkg.conf
/opt/bin/opkg update
/opt/bin/opkg install busybox
/opt/bin/opkg install entware-opt
echo done
EOF

optware_bootstrap_patch_installer "$source_installer" "$patched_installer"
[ "$(sed -n '1p' "$patched_installer")" = '#!/bin/sh' ]
[ "$(sed -n '2p' "$patched_installer")" = 'set -e' ]
grep -q '^URL=https://bin.entware.net/${ARCH}/installer$' "$patched_installer"
[ "$(grep -c '^wget -T 60 ' "$patched_installer")" -eq 2 ]
grep -q '^if ! sed -i "s|http://bin.entware.net/|https://bin.entware.net/|g" /opt/etc/opkg.conf; then$' "$patched_installer"
grep -q '^if grep -q "http://" /opt/etc/opkg.conf; then$' "$patched_installer"
! grep -q 'http://' "$patched_installer"
sh -n "$patched_installer"
echo "Entware installer gains fail-fast HTTPS downloads and bounded timeouts: PASS"

cat > "$test_dir/opkg.conf" <<'EOF'
src/gz entware http://bin.entware.net/mipselsf-k3.4/installer
src/gz entware-extra http://bin.entware.net/mipselsf-k3.4/installer-extra
EOF
sed -i 's|http://bin.entware.net/|https://bin.entware.net/|g' "$test_dir/opkg.conf"
if grep -q 'http://' "$test_dir/opkg.conf"; then
    echo "insecure package feed survived the TLS rewrite" >&2
    exit 1
fi
grep -q '^src/gz entware https://' "$test_dir/opkg.conf"
grep -q '^src/gz entware-extra https://' "$test_dir/opkg.conf"
echo "Entware package feeds are upgraded to HTTPS before opkg update: PASS"

sed 's|http://bin.entware.net/|http://attacker.invalid/|' "$source_installer" > "$test_dir/unknown.raw"
if optware_bootstrap_patch_installer "$test_dir/unknown.raw" "$test_dir/unknown.sh"; then
    echo "unknown HTTP origin was accepted" >&2
    exit 1
fi
[ ! -e "$test_dir/unknown.sh" ]
echo "unknown installer HTTP origins fail closed: PASS"

grep -v 'wget $URL/opkg.conf' "$source_installer" > "$test_dir/missing.raw"
if optware_bootstrap_patch_installer "$test_dir/missing.raw" "$test_dir/missing.sh"; then
    echo "installer without opkg.conf download anchor was accepted" >&2
    exit 1
fi
[ ! -e "$test_dir/missing.sh" ]
cat "$source_installer" > "$test_dir/duplicate.raw"
printf '%s\n' 'wget $URL/opkg.conf -O /opt/etc/opkg.conf' >> "$test_dir/duplicate.raw"
if optware_bootstrap_patch_installer "$test_dir/duplicate.raw" "$test_dir/duplicate.sh"; then
    echo "duplicate installer download anchors were accepted" >&2
    exit 1
fi
[ ! -e "$test_dir/duplicate.sh" ]
echo "missing and duplicate upstream download anchors fail closed: PASS"

ln -s "$source_installer" "$test_dir/source-link"
if optware_bootstrap_patch_installer "$test_dir/source-link" "$test_dir/link.sh"; then
    echo "symlink installer source was accepted" >&2
    exit 1
fi
printf '%s\n' 'preserve-existing' > "$test_dir/existing.sh"
if optware_bootstrap_patch_installer "$source_installer" "$test_dir/existing.sh"; then
    echo "existing installer destination was overwritten" >&2
    exit 1
fi
[ "$(cat "$test_dir/existing.sh")" = 'preserve-existing' ]
echo "installer patching rejects symlink inputs and preserves existing targets: PASS"

# Existing installations must not bypass package-feed transport validation.
cat > "$test_dir/secure-opkg.conf" <<'EOF'
# Comments are not executable feed declarations: http://legacy.invalid
src/gz entware https://bin.entware.net/mipselsf-k3.4
src local file:/opt/packages
src local-absolute file:///opt/packages-absolute
dest root /
EOF
optware_bootstrap_config_is_secure "$test_dir/secure-opkg.conf" || {
    echo "secure HTTPS/local Entware feeds were rejected" >&2
    exit 1
}

cat > "$test_dir/http-opkg.conf" <<'EOF'
src/gz entware http://bin.entware.net/mipselsf-k3.4
EOF
if optware_bootstrap_config_is_secure "$test_dir/http-opkg.conf"; then
    echo "existing Entware HTTP feed was accepted" >&2
    exit 1
fi

cat > "$test_dir/ftp-opkg.conf" <<'EOF'
src/gz entware ftp://packages.example.invalid/entware
EOF
if optware_bootstrap_config_is_secure "$test_dir/ftp-opkg.conf"; then
    echo "existing Entware FTP feed was accepted" >&2
    exit 1
fi

cat > "$test_dir/remote-file-opkg.conf" <<'EOF'
src/gz entware file://packages.example.invalid/entware
EOF
if optware_bootstrap_config_is_secure "$test_dir/remote-file-opkg.conf"; then
    echo "remote-authority file feed was accepted as local" >&2
    exit 1
fi

cat > "$test_dir/malformed-opkg.conf" <<'EOF'
src/gz entware https:///missing-host
src/gz missing-host https://?query
src/custom other https://packages.example.invalid/entware
EOF
if optware_bootstrap_config_is_secure "$test_dir/malformed-opkg.conf"; then
    echo "malformed Entware source declarations were accepted" >&2
    exit 1
fi

printf '%s\\n' 'dest root /' > "$test_dir/no-feed-opkg.conf"
if optware_bootstrap_config_is_secure "$test_dir/no-feed-opkg.conf"; then
    echo "Entware config without a package source was accepted" >&2
    exit 1
fi

: > "$test_dir/empty-opkg.conf"
if optware_bootstrap_config_is_secure "$test_dir/empty-opkg.conf"; then
    echo "empty Entware feed configuration was accepted" >&2
    exit 1
fi

ln -s "$test_dir/secure-opkg.conf" "$test_dir/linked-opkg.conf"
if optware_bootstrap_config_is_secure "$test_dir/linked-opkg.conf"; then
    echo "symlinked Entware feed configuration was accepted" >&2
    exit 1
fi

echo "Existing Entware installations cannot bypass HTTPS feed validation: PASS"
echo "Entware rejects file feeds with remote URI authorities: PASS"

# Run the real updater with the optional ash command builtin deliberately unavailable.
# Mountpoint is stubbed; wget records the real request and fails before network access.
bootstrap_fixture="$test_dir/no-command-builtin"
bootstrap_bin="$bootstrap_fixture/bin"
mkdir -p "$bootstrap_bin" "$bootstrap_fixture/opt"
printf '%s\n' 'fixture CA bundle' > "$bootstrap_fixture/ca-bundle.crt"
cp "$(dirname "$0")/../optware_bootstrap_policy.sh" "$bootstrap_fixture/optware_bootstrap_policy.sh"
cat > "$bootstrap_bin/mountpoint" <<'EOF'
#!/bin/sh
exit 0
EOF
cat > "$bootstrap_bin/wget" <<'EOF'
#!/bin/sh
printf '%s\n' "$*" >> "$OPTWARE_TEST_WGET_LOG"
exit 77
EOF
cat > "$bootstrap_bin/logger" <<'EOF'
#!/bin/sh
printf '%s\n' "$*" >> "$OPTWARE_TEST_LOGGER_LOG"
exit 0
EOF
chmod 755 "$bootstrap_bin/mountpoint" "$bootstrap_bin/wget" "$bootstrap_bin/logger"

sed \
    -e "s|ca_bundle=\"/etc/ssl/certs/ca-certificates.crt\"|ca_bundle=\"$bootstrap_fixture/ca-bundle.crt\"|" \
    -e "s|bootstrap_helper=\"/usr/lib/optware_bootstrap_policy.sh\"|bootstrap_helper=\"$bootstrap_fixture/optware_bootstrap_policy.sh\"|" \
    -e "s|mountpoint -q /opt|mountpoint -q $bootstrap_fixture/opt|g" \
    -e "s|/opt/|$bootstrap_fixture/opt/|g" \
    "$(dirname "$0")/../opt-opkg-upd.sh" > "$bootstrap_fixture/opt-opkg-upd.sh"
{
    IFS= read -r updater_shebang
    printf '%s\n' "$updater_shebang" 'command() { return 127; }'
    sed '1d' "$bootstrap_fixture/opt-opkg-upd.sh"
} < "$bootstrap_fixture/opt-opkg-upd.sh" > "$bootstrap_fixture/opt-opkg-upd.no-command.sh"
chmod 755 "$bootstrap_fixture/opt-opkg-upd.no-command.sh"

OPTWARE_TEST_WGET_LOG="$bootstrap_fixture/wget.log"
OPTWARE_TEST_LOGGER_LOG="$bootstrap_fixture/logger.log"
export OPTWARE_TEST_WGET_LOG OPTWARE_TEST_LOGGER_LOG
if PATH="$bootstrap_bin:$PATH" sh "$bootstrap_fixture/opt-opkg-upd.no-command.sh"; then
    echo "Entware bootstrap unexpectedly succeeded despite the injected wget failure" >&2
    exit 1
else
    bootstrap_status=$?
fi
[ "$bootstrap_status" -eq 1 ] || {
    echo "Entware bootstrap returned $bootstrap_status instead of expected wget failure status 1" >&2
    exit 1
}
if [ ! -f "$bootstrap_fixture/wget.log" ]; then
    echo "Entware bootstrap did not reach the real wget call without command -v" >&2
    echo "bootstrap logger output:" >&2
    cat "$bootstrap_fixture/logger.log" >&2 || :
    echo "generated helper path:" >&2
    grep '^bootstrap_helper=' "$bootstrap_fixture/opt-opkg-upd.no-command.sh" >&2 || :
    echo "generated mountpoint call:" >&2
    grep '^mountpoint ' "$bootstrap_fixture/opt-opkg-upd.no-command.sh" >&2 || :
    echo "generated staging call:" >&2
    grep 'bootstrap_tmp_dir=' "$bootstrap_fixture/opt-opkg-upd.no-command.sh" >&2 || :
    exit 1
fi
grep -q -- '-q -T 60 -O ' "$bootstrap_fixture/wget.log" || {
    echo "Entware bootstrap wget invocation did not retain the verified HTTPS options" >&2
    cat "$bootstrap_fixture/wget.log" >&2 || :
    exit 1
}
grep -q 'Verified HTTPS download of Entware installer failed' "$bootstrap_fixture/logger.log" || {
    echo "Entware bootstrap did not preserve its expected download-failure path" >&2
    exit 1
}
echo "Entware bootstrap reaches HTTPS download without optional ash command -v builtin: PASS"

