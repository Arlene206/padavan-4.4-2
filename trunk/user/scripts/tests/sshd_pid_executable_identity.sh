#!/bin/sh
set -eu

repo_root=$(CDPATH= cd -- "$(dirname "$0")/../../../../" && pwd)
sshd_script="$repo_root/trunk/user/openssh/sshd.sh"
[ -r "$sshd_script" ]

tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/sshd-pid-identity.XXXXXX")
cleanup()
{
	rm -rf "$tmpdir"
}
trap cleanup EXIT HUP INT TERM

# Load only the production identity function; sourcing sshd.sh would execute
# its command dispatcher and require a real OpenSSL/daemon installation.
identity_function=$(sed -n '/^sshd_process_start_time()/,/^func_reload()/p' "$sshd_script" | sed '$d')
[ -n "$identity_function" ]
eval "$identity_function"

expected_bin="$tmpdir/sshd-real"
alias_bin="$tmpdir/sshd-alias"
other_bin="$tmpdir/other-root-daemon"
printf '#!/bin/sh\nexit 0\n' > "$expected_bin"
printf '#!/bin/sh\nexit 0\n' > "$other_bin"
chmod 755 "$expected_bin" "$other_bin"
ln -s "$expected_bin" "$alias_bin"

proc_root="$tmpdir/proc"
proc_dir="$proc_root/4242"
mkdir -p "$proc_dir"
printf 'sshd\n' > "$proc_dir/comm"
printf 'Name:\tsshd\nUid:\t0\t0\t0\t0\n' > "$proc_dir/status"
stat_fields='S'
stat_index=1
while [ "$stat_index" -le 18 ]; do
	stat_fields="$stat_fields $stat_index"
	stat_index=$((stat_index + 1))
done
stat_fields="$stat_fields 98765"
printf '4242 (sshd) %s\n' "$stat_fields" > "$proc_dir/stat"
ln -s "$expected_bin" "$proc_dir/exe"

SSHD_PROC_ROOT="$proc_root"
sshd_bin="$alias_bin"
export SSHD_PROC_ROOT
export sshd_bin

actual_start=$(sshd_process_start_time 4242)
[ "$actual_start" = 98765 ]

# A syntactically numeric zero is not a process generation. Reject it before
# exporting a token that func_reload could compare before sending SIGHUP.
stat_fields_zero="${stat_fields% 98765} 0"
printf '4242 (sshd) %s\n' "$stat_fields_zero" > "$proc_dir/stat"
if sshd_process_start_time 4242 > "$tmpdir/zero-start.out" 2>/dev/null; then
	echo "sshd PID identity accepted a zero start_time generation" >&2
	exit 1
fi
[ ! -s "$tmpdir/zero-start.out" ] || {
	echo "sshd PID identity published a zero start_time token" >&2
	exit 1
}
echo "test_rejects_zero_start_time: PASS"

stat_fields="${stat_fields% 98765} 98765"
printf '4242 (sshd) %s\n' "$stat_fields" > "$proc_dir/stat"

# A root-owned process can set its comm to "sshd"; the PID must still be
# rejected when /proc/PID/exe does not resolve to the configured OpenSSH.
rm "$proc_dir/exe"
ln -s "$other_bin" "$proc_dir/exe"
if sshd_process_start_time 4242 >/dev/null 2>&1; then
	echo "sshd PID identity accepted a different root executable with comm=sshd" >&2
	exit 1
fi
echo "test_rejects_same_comm_wrong_executable: PASS"

rm "$proc_dir/exe"
ln -s "$expected_bin (deleted)" "$proc_dir/exe"
if sshd_process_start_time 4242 >/dev/null 2>&1; then
	echo "sshd PID identity accepted a deleted executable" >&2
	exit 1
fi

echo "sshd PID reload executable identity regression: PASS"
