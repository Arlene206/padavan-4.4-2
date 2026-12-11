#!/bin/sh
set -e

fail()
{
    echo "$*" >&2
    exit 1
}
repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)
test_root=$(mktemp -d /tmp/adbyby-firewall-snapshot.XXXXXX)
trap 'rm -rf "$test_root"' EXIT HUP INT TERM
mkdir -m 700 "$test_root/bin" "$test_root/private" "$test_root/ipset-state"
cat > "$test_root/bin/nvram" <<'EOF'
#!/bin/sh
case "$1" in
    get|get_checked)
        case "$2" in
            http_username) printf '%s\n' root ;;
            *) printf '%s\n' 0 ;;
        esac
        ;;
    set) exit 0 ;;
    *) exit 0 ;;
esac
EOF
cat > "$test_root/bin/logger" <<'EOF'
#!/bin/sh
exit 0
EOF
cat > "$test_root/bin/iptables-save" <<'EOF'
#!/bin/sh
if [ "${FAIL_IPTABLES_SAVE:-0}" = "1" ]; then exit 1; fi
case "${ADBYBY_TEST_FW_POST:-initial}" in
    absent) exit 0 ;;
    stale)
        printf '%s\n' '*nat' ':ADBYBY - [0:0]' '-A PREROUTING -p tcp --dport 80 -j ADBYBY'
        exit 0
        ;;
    stale_bare_jump)
        printf '%s\n' '*nat' '-A PREROUTING -j ADBYBY'
        exit 0
        ;;
    error) exit 53 ;;
    initial) ;;
    *) exit 2 ;;
esac
cat <<'RULES'
*filter
:FORWARD ACCEPT [0:0]
:OUTPUT ACCEPT [0:0]
-A FORWARD -m set --match-set blockip dst -j DROP
-A OUTPUT -m set --match-set blockip dst -j DROP
COMMIT
*nat
:PREROUTING ACCEPT [0:0]
:OUTPUT ACCEPT [0:0]
:ADBYBY - [0:0]
-A OUTPUT -p tcp -j ADBYBY
-A PREROUTING -p tcp -j ADBYBY
COMMIT
RULES
EOF
cat > "$test_root/bin/iptables" <<'EOF'
#!/bin/sh
printf '%s\n' "$*" >> "$TEST_COMMAND_LOG"
if [ -n "${FAIL_IPTABLES_MATCH:-}" ] && [ "$*" = "$FAIL_IPTABLES_MATCH" ]; then
    exit 1
fi
exit 0
EOF
cat > "$test_root/bin/ipset" <<'EOF'
#!/bin/sh
printf '%s\n' "$*" >> "$TEST_IPSET_LOG"
exist=0
if [ "$1" = "-!" ]; then
    exist=1
    shift
fi
command="$1"
shift
state="$TEST_IPSET_STATE"
case "$command" in
    create|-N)
        name="$1"
        if [ -e "$state/$name" ]; then
            [ "$exist" = "1" ] && exit 0
            exit 1
        fi
        : > "$state/$name"
        ;;
    destroy|-X)
        name="$1"
        if [ ! -e "$state/$name" ]; then
            [ "$exist" = "1" ] && exit 0
            exit 1
        fi
        rm -f "$state/$name"
        ;;
    flush|-F)
        name="$1"
        [ -f "$state/$name" ] || exit 1
        : > "$state/$name"
        ;;
    list)
        if [ "$1" = "-name" ]; then
            case "${ADBYBY_TEST_IPSET_POST:-initial}" in
                absent) exit 0 ;;
                stale) printf '%s\n' adbyby_esc; exit 0 ;;
                error) exit 54 ;;
                initial)
                    for set_file in "$state"/*; do
                        [ -f "$set_file" ] || continue
                        printf '%s\n' "${set_file##*/}"
                    done
                    exit 0
                    ;;
                *) exit 2 ;;
            esac
        fi
        [ -f "$state/$1" ] && exit 0
        exit 1
        ;;
    swap)
        first="$1"
        second="$2"
        [ -f "$state/$first" ] && [ -f "$state/$second" ] || exit 1
        temporary="$state/.swap.$"
        if cp "$state/$first" "$temporary" &&
           cp "$state/$second" "$state/$first" &&
           mv "$temporary" "$state/$second"; then
            exit 0
        fi
        exit 1
        ;;
    rename)
        first="$1"
        second="$2"
        [ -f "$state/$first" ] && [ ! -e "$state/$second" ] || exit 1
        mv "$state/$first" "$state/$second" || exit 1
        exit 0
        ;;
    restore)
        while IFS=' ' read -r operation set_name entry; do
            [ -n "$operation" ] || continue
            [ "$operation" = "add" ] || exit 1
            [ -f "$state/$set_name" ] || exit 1
            printf '%s\n' "$entry" >> "$state/$set_name" || exit 1
        done
        if [ "$FAIL_IPSET_RESTORE" = "1" ]; then
            exit 1
        fi
        ;;
    *)
        exit 0
        ;;
esac
exit 0
EOF
chmod 700 "$test_root/bin/"*
PATH="$test_root/bin:$PATH"
export PATH
TEST_COMMAND_LOG="$test_root/iptables.log"
TEST_IPSET_LOG="$test_root/ipset.log"
TEST_SNAPSHOT_LOG="$test_root/snapshot.log"
TEST_IPSET_STATE="$test_root/ipset-state"
export TEST_COMMAND_LOG TEST_IPSET_LOG TEST_SNAPSHOT_LOG TEST_IPSET_STATE
. "$repo_root/trunk/user/adbyby/adbyby.sh" test-source >/dev/null
# The production launcher now loads mutable settings under the lifecycle lock.
# The host fixture calls helpers directly, so initialize the same locked snapshot.
adbyby_refresh_nvram_state
snapshot="$test_root/private/.adbyby.save";sentinel="$test_root/sentinel"
printf 'preserve-me\n' > "$sentinel";ln -s "$sentinel" "$snapshot"
save_adbyby_rule_snapshot "$test_root/private"
[ -f "$snapshot" ]&&[ ! -L "$snapshot" ];[ "$(stat -c %a "$snapshot")" = "600" ]
grep -F -- "-I OUTPUT 1 -p tcp -j ADBYBY" "$snapshot" >/dev/null
grep -F -- "-I PREROUTING 1 -p tcp -j ADBYBY" "$snapshot" >/dev/null
grep -F -- "-I FORWARD 1 -m set --match-set blockip dst -j DROP" "$snapshot" >/dev/null
grep -F -- "-I OUTPUT 1 -m set --match-set blockip dst -j DROP" "$snapshot" >/dev/null
grep -F -- ":ADBYBY - [0:0]" "$snapshot" >/dev/null
[ "$(cat "$sentinel")" = "preserve-me" ]
printf 'known-good\n' > "$snapshot"
FAIL_IPTABLES_SAVE=1
export FAIL_IPTABLES_SAVE
if save_adbyby_rule_snapshot "$test_root/private"; then
    echo "unexpectedly accepted failed iptables-save" >&2
    exit 1
fi
unset FAIL_IPTABLES_SAVE
[ "$(cat "$snapshot")" = "known-good" ]

# Disabling Adbyby removes the restore snapshot and abandoned staging files.
printf 'partial\n' > "$test_root/private/.adbyby-save.raw.dead"
printf 'partial\n' > "$test_root/private/.adbyby-save.next.dead"
if ! adbyby_remove_rule_snapshot "$test_root/private"; then
    echo "failed to remove private Adbyby restore snapshot" >&2
    exit 1
fi
[ ! -e "$snapshot" ]
[ ! -e "$test_root/private/.adbyby-save.raw.dead" ]
[ ! -e "$test_root/private/.adbyby-save.next.dead" ]
# A symlinked save directory must not redirect cleanup into its target.
mkdir -m 700 "$test_root/snapshot-target"
printf 'keep\n' > "$test_root/snapshot-target/.adbyby.save"
ln -s "$test_root/snapshot-target" "$test_root/snapshot-link"
if adbyby_remove_rule_snapshot "$test_root/snapshot-link"; then
    echo "unexpectedly cleaned a symlinked save directory" >&2
    exit 1
fi
[ "$(cat "$test_root/snapshot-target/.adbyby.save")" = "keep" ]
# Absence of the volatile private directory is normal during early boot.
adbyby_remove_rule_snapshot "$test_root/missing-private"
echo "Adbyby private firewall snapshot staging and stale-state cleanup regression: OK"

# del_rule treats already-absent state as success, but cannot hide a
# failed delete when the post-state still contains the chain/rule or set.
adbyby_remove_rule_snapshot() { return 0; }
ADBYBY_TEST_FW_POST=absent
ADBYBY_TEST_IPSET_POST=absent
export ADBYBY_TEST_FW_POST ADBYBY_TEST_IPSET_POST

: > "$TEST_COMMAND_LOG"
: > "$TEST_IPSET_LOG"
if ! del_rule; then fail "confirmed absent firewall/ipset state was not idempotent"; fi

# Even if a delete command itself fails, a surviving chain is detected.
ADBYBY_TEST_FW_POST=stale
FAIL_IPTABLES_MATCH='-t nat -X ADBYBY'
export FAIL_IPTABLES_MATCH
: > "$TEST_COMMAND_LOG"
if del_rule; then fail "surviving Adbyby iptables chain was reported clean"; fi
grep -F -- '-t nat -X ADBYBY' "$TEST_COMMAND_LOG" >/dev/null || fail "chain delete was not attempted"
unset FAIL_IPTABLES_MATCH

# The parser must also catch a valid jump with no options between
# the source chain and target, independently of chain-declaration detection.
ADBYBY_TEST_FW_POST=stale_bare_jump
ADBYBY_TEST_IPSET_POST=absent
if del_rule; then fail "bare Adbyby jump was reported clean"; fi

# A remaining managed ipset or an unavailable post-state query is UNKNOWN.
ADBYBY_TEST_FW_POST=absent
ADBYBY_TEST_IPSET_POST=stale
if del_rule; then fail "surviving Adbyby ipset was reported clean"; fi
ADBYBY_TEST_IPSET_POST=error
if del_rule; then fail "ipset post-state read failure was reported clean"; fi
ADBYBY_TEST_IPSET_POST=absent
ADBYBY_TEST_FW_POST=error
if del_rule; then fail "iptables post-state read failure was reported clean"; fi
echo "Adbyby firewall and ipset deletion postcondition / UNKNOWN handling: PASS"
ADBYBY_TEST_FW_POST=initial
ADBYBY_TEST_IPSET_POST=initial

# Use an isolated configuration directory and avoid exercising the live snapshot path here.
PROG_PATH="$test_root/private"
DATA_PATH="$PROG_PATH/data"
mkdir -p "$DATA_PATH"
# An existing stable set must be swapped, not appended to: entries removed
# from the persistent list must disappear during an in-place firewall rebuild.
printf '198.51.100.7\n' > "$TEST_IPSET_STATE/blockip"
printf '203.0.113.9\n203.0.113.0/24\n' > "$PROG_PATH/blockip.conf"
: > "$TEST_IPSET_LOG"
if ! adbyby_refresh_blockip_set; then
    echo "failed to replace an existing blockip set" >&2
    exit 1
fi
printf '203.0.113.9\n203.0.113.0/24\n' > "$test_root/expected-blockip"
cmp "$test_root/expected-blockip" "$TEST_IPSET_STATE/blockip"
grep -F 'swap adbyby_' "$TEST_IPSET_LOG" >/dev/null
for staged_set in "$TEST_IPSET_STATE"/adbyby_*; do
    [ ! -e "$staged_set" ] || {
        echo "orphaned blockip staging set: $staged_set" >&2
        exit 1
    }
done

# A partial restore failure must discard only the staging set and preserve
# the complete last-known-good live blockip inventory.
printf '192.0.2.44\n' > "$TEST_IPSET_STATE/blockip"
printf '192.0.2.99\n' > "$PROG_PATH/blockip.conf"
FAIL_IPSET_RESTORE=1
export FAIL_IPSET_RESTORE
if adbyby_refresh_blockip_set; then
    echo "unexpectedly published a partially restored blockip set" >&2
    exit 1
fi
unset FAIL_IPSET_RESTORE
[ "$(cat "$TEST_IPSET_STATE/blockip")" = "192.0.2.44" ]
for staged_set in "$TEST_IPSET_STATE"/adbyby_*; do
    [ ! -e "$staged_set" ] || {
        echo "orphaned blockip staging set: $staged_set" >&2
        exit 1
    }
done

# Cold boot has no stable target, so publish by rename after the staged set
# has been fully populated.
rm -f "$TEST_IPSET_STATE/blockip"
printf '198.51.100.0/24\n' > "$PROG_PATH/blockip.conf"
: > "$TEST_IPSET_LOG"
if ! adbyby_refresh_blockip_set; then
    echo "failed to create blockip on cold boot" >&2
    echo "ipset log=$TEST_IPSET_LOG" >&2
    cat "$TEST_IPSET_LOG" >&2
    ls -la "$TEST_IPSET_STATE" >&2
    exit 1
fi
[ "$(cat "$TEST_IPSET_STATE/blockip")" = "198.51.100.0/24" ]
grep -F 'rename adbyby_' "$TEST_IPSET_LOG" >/dev/null
for staged_set in "$TEST_IPSET_STATE"/adbyby_*; do
    [ ! -e "$staged_set" ] || {
        echo "orphaned blockip staging set: $staged_set" >&2
        exit 1
    }
done

: > "$PROG_PATH/blockip.conf"
save_adbyby_rule_snapshot()
{
    printf 'saved\n' >> "$TEST_SNAPSHOT_LOG"
    return 0
}

# A partial nat-chain build must fail before the PREROUTING hook is installed.
: > "$TEST_COMMAND_LOG"
: > "$TEST_IPSET_LOG"
: > "$TEST_SNAPSHOT_LOG"
FAIL_IPTABLES_MATCH='-t nat -A ADBYBY -d 10.0.0.0/8 -j RETURN'
export FAIL_IPTABLES_MATCH
if add_rule; then
    echo "unexpectedly accepted a failed ADBYBY chain mutation" >&2
    exit 1
fi
unset FAIL_IPTABLES_MATCH
grep -F -- '-t nat -F ADBYBY' "$TEST_COMMAND_LOG" >/dev/null
if grep -F -- '-t nat -I PREROUTING -p tcp --dport 80 -j ADBYBY' "$TEST_COMMAND_LOG" >/dev/null; then
    echo "installed PREROUTING hook after a chain mutation failed" >&2
    exit 1
fi
[ ! -s "$TEST_SNAPSHOT_LOG" ]

# Failed ipset restore must propagate and trigger cleanup before traffic is redirected.
: > "$TEST_COMMAND_LOG"
: > "$TEST_IPSET_LOG"
: > "$TEST_SNAPSHOT_LOG"
FAIL_IPSET_RESTORE=1
export FAIL_IPSET_RESTORE
if add_rule; then
    echo "unexpectedly accepted a failed ipset restore" >&2
    exit 1
fi
unset FAIL_IPSET_RESTORE
grep -F -- '-! restore' "$TEST_IPSET_LOG" >/dev/null
grep -F -- '-t nat -F ADBYBY' "$TEST_COMMAND_LOG" >/dev/null
if grep -F -- '-t nat -I PREROUTING -p tcp --dport 80 -j ADBYBY' "$TEST_COMMAND_LOG" >/dev/null; then
    echo "installed PREROUTING hook after ipset restore failed" >&2
    exit 1
fi
[ ! -s "$TEST_SNAPSHOT_LOG" ]

# A failed final hook insertion must still request cleanup and must not publish a snapshot.
: > "$TEST_COMMAND_LOG"
: > "$TEST_IPSET_LOG"
: > "$TEST_SNAPSHOT_LOG"
FAIL_IPTABLES_MATCH='-t nat -I PREROUTING -p tcp --dport 80 -j ADBYBY'
export FAIL_IPTABLES_MATCH
if add_rule; then
    echo "unexpectedly accepted a failed PREROUTING insertion" >&2
    exit 1
fi
unset FAIL_IPTABLES_MATCH
grep -F -- '-t nat -D PREROUTING -p tcp --dport 80 -j ADBYBY' "$TEST_COMMAND_LOG" >/dev/null
grep -F -- '-t nat -F ADBYBY' "$TEST_COMMAND_LOG" >/dev/null
[ ! -s "$TEST_SNAPSHOT_LOG" ]

# The full path succeeds when every required firewall/ipset operation succeeds.
: > "$TEST_COMMAND_LOG"
: > "$TEST_IPSET_LOG"
: > "$TEST_SNAPSHOT_LOG"
if ! add_rule; then
    echo "unexpectedly rejected a successful firewall setup" >&2
    exit 1
fi
grep -F -- '-t nat -I PREROUTING -p tcp --dport 80 -j ADBYBY' "$TEST_COMMAND_LOG" >/dev/null
grep -F -- '-I FORWARD -m set --match-set blockip dst -j DROP' "$TEST_COMMAND_LOG" >/dev/null
grep -F -- '-I OUTPUT -m set --match-set blockip dst -j DROP' "$TEST_COMMAND_LOG" >/dev/null
[ -s "$TEST_SNAPSHOT_LOG" ]
# A failed restore-snapshot removal must survive later successful kernel
# cleanup commands; otherwise a future firewall rebuild can resurrect rules.
adbyby_remove_rule_snapshot() {
    printf '%s\n' 'snapshot-remove-attempted' >> "$TEST_SNAPSHOT_LOG"
    return 41
}
: > "$TEST_COMMAND_LOG"
: > "$TEST_IPSET_LOG"
: > "$TEST_SNAPSHOT_LOG"
if del_rule; then
    echo "del_rule hid a failed restore-snapshot removal" >&2
    exit 1
else
    del_rule_status=$?
fi
[ "$del_rule_status" -eq 41 ]
grep -Fqx 'snapshot-remove-attempted' "$TEST_SNAPSHOT_LOG"
grep -F -- '-t nat -D PREROUTING -p tcp --dport 80 -j ADBYBY' "$TEST_COMMAND_LOG" >/dev/null
grep -F -- '-t nat -F ADBYBY' "$TEST_COMMAND_LOG" >/dev/null
grep -F -- '-t nat -X ADBYBY' "$TEST_COMMAND_LOG" >/dev/null
grep -F -- '-D FORWARD -m set --match-set blockip dst -j DROP' "$TEST_COMMAND_LOG" >/dev/null
grep -F -- '-X blockip' "$TEST_IPSET_LOG" >/dev/null
echo "Adbyby firewall snapshot cleanup failure remains visible: PASS"

echo "Adbyby firewall setup failure propagation and cleanup regression: OK"
