#!/bin/sh
set -eu
script_dir=$(CDPATH= cd -- "$(dirname "$0")" && pwd)
repo_root=$(CDPATH= cd -- "$script_dir/../../../.." && pwd)
source_file="$repo_root/trunk/user/adbyby/adbyby.sh"
test_root=$(mktemp -d /tmp/adbyby-custom-config.XXXXXX)
trap 'rm -rf "$test_root"' EXIT HUP INT TERM
. "$source_file" check >/dev/null
PROG_PATH="$test_root/adbyby"
DATA_PATH="$PROG_PATH/data"
ADBYBY_STORAGE_DIR="$test_root/storage"
mkdir -p "$PROG_PATH" "$DATA_PATH" "$ADBYBY_STORAGE_DIR"
logger() { :; }
fail() { echo "Adbyby custom config transaction: FAIL: $*" >&2; exit 1; }

cat > "$ADBYBY_STORAGE_DIR/adbyby_rules.sh" <<'EOF_RULES'
! rule comments

||rules.example^
EOF_RULES
cat > "$ADBYBY_STORAGE_DIR/adbyby_blockip.sh" <<'EOF_BLOCK'
! block comments
203.0.113.8
EOF_BLOCK
cat > "$ADBYBY_STORAGE_DIR/adbyby_adblack.sh" <<'EOF_BLACK'
! black comments
ads.example
EOF_BLACK
cat > "$ADBYBY_STORAGE_DIR/adbyby_adesc.sh" <<'EOF_DESC'
! desc comments

EOF_DESC
cat > "$ADBYBY_STORAGE_DIR/adbyby_adhost.sh" <<'EOF_HOST'
! host comments
host.example
EOF_HOST
for name in rules.txt blockip.conf adblack.conf adesc.conf adhost.conf; do
    printf 'last-good %s\n' "$name" > "$PROG_PATH/$name"
done

test_grep_failure=
test_grep_source=
test_grep_name=
test_mv_failure_target=
grep()
{
    case "$test_grep_failure" in
        first)
            if [ "$#" -eq 3 ] && [ "$1" = "-v" ] && [ "$2" = "^!" ] &&
               [ "$3" = "$test_grep_source" ]; then
                printf 'partial first filter output\n'
                return 2
            fi
            ;;
        second)
            if [ "$#" -eq 3 ] && [ "$1" = "-v" ] && [ "$2" = "^$" ]; then
                case "$3" in */"$test_grep_name".uncommented)
                    printf 'partial second filter output\n'
                    return 2
                    ;;
                esac
            fi
            ;;
    esac
    command grep "$@"
}
mv()
{
    if [ "$#" -eq 3 ] && [ "$3" = "$test_mv_failure_target" ] &&
       [ -n "$test_mv_failure_target" ]; then
        test_mv_failure_target=
        return 2
    fi
    command mv "$@"
}
assert_no_stage()
{
    for candidate in "$PROG_PATH"/.adbyby-custom-config.* "$PROG_PATH"/.custom-config-transaction; do
        [ ! -e "$candidate" ] && [ ! -L "$candidate" ] || fail "transaction residue remains: $candidate"
    done
}
snapshot_outputs()
{
    mkdir -p "$test_root/snapshot"
    for name in rules.txt blockip.conf adblack.conf adesc.conf adhost.conf; do
        cp -p "$PROG_PATH/$name" "$test_root/snapshot/$name"
    done
}
assert_outputs_unchanged()
{
    for name in rules.txt blockip.conf adblack.conf adesc.conf adhost.conf; do
        cmp -s "$test_root/snapshot/$name" "$PROG_PATH/$name" || fail "$name changed after rejected transaction"
    done
}

adbyby_prepare_custom_config_files || fail "valid custom config transaction failed"
[ "$(cat "$PROG_PATH/rules.txt")" = '||rules.example^' ] || fail "rules.txt filter result incorrect"
[ "$(cat "$PROG_PATH/blockip.conf")" = '203.0.113.8' ] || fail "blockip.conf filter result incorrect"
[ "$(cat "$PROG_PATH/adblack.conf")" = 'ads.example' ] || fail "adblack.conf filter result incorrect"
[ ! -s "$PROG_PATH/adesc.conf" ] || fail "comment-only input was not accepted as empty"
[ "$(cat "$PROG_PATH/adhost.conf")" = 'host.example' ] || fail "adhost.conf filter result incorrect"
[ "$(stat -c '%a' "$PROG_PATH/rules.txt")" = 644 ] || fail "published config mode changed"
assert_no_stage

snapshot_outputs
test_grep_failure=first
test_grep_source="$ADBYBY_STORAGE_DIR/adbyby_blockip.sh"
if adbyby_prepare_custom_config_files; then fail "first grep failure was accepted"; else status=$?; fi
[ "$status" -eq 2 ] || fail "first grep error status changed"
assert_outputs_unchanged
assert_no_stage
test_grep_failure=

snapshot_outputs
test_grep_failure=second
test_grep_name=adhost.conf
if adbyby_prepare_custom_config_files; then fail "second grep failure was accepted"; else status=$?; fi
[ "$status" -eq 2 ] || fail "second grep error status changed"
assert_outputs_unchanged
assert_no_stage
test_grep_failure=

snapshot_outputs
test_mv_failure_target="$PROG_PATH/adblack.conf"
if adbyby_prepare_custom_config_files; then fail "publication rename failure was accepted"; else status=$?; fi
[ "$status" -eq 2 ] || fail "publication rename failure status changed"
assert_outputs_unchanged
assert_no_stage
# The helper runs in a subshell, so reset the parent fixture injection explicitly.
test_mv_failure_target=

manual_stage="$PROG_PATH/.adbyby-custom-config.$$.0"
mkdir "$manual_stage"
chmod 0700 "$manual_stage"
for name in rules.txt blockip.conf adblack.conf adesc.conf adhost.conf; do
    if [ "$name" = "adhost.conf" ]; then
        printf 'absent\n' > "$manual_stage/$name.state"
        printf 'interrupted generation\n' > "$PROG_PATH/$name"
    else
        printf 'present\n' > "$manual_stage/$name.state"
        printf 'journal previous %s\n' "$name" > "$manual_stage/$name.previous"
        printf 'interrupted generation\n' > "$PROG_PATH/$name"
    fi
done
printf '%s\n' "$manual_stage" > "$PROG_PATH/.custom-config-transaction"
chmod 0600 "$PROG_PATH/.custom-config-transaction"
adbyby_recover_custom_config_transaction || fail "interrupted transaction recovery failed"
for name in rules.txt blockip.conf adblack.conf adesc.conf; do
    [ "$(cat "$PROG_PATH/$name")" = "journal previous $name" ] || fail "$name journal restoration incorrect"
done
[ ! -e "$PROG_PATH/adhost.conf" ] || fail "absent-before-transaction output was not removed"
assert_no_stage
echo "Adbyby custom config checked filtering, private staging, rollback and crash recovery: PASS"
