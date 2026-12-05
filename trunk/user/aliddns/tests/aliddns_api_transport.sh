#!/bin/sh
set -eu
TEST_DIR="$(mktemp -d)"
trap 'rm -rf "$TEST_DIR"' EXIT HUP INT TERM
SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
SOURCE="$SCRIPT_DIR/../aliddns.sh"
FUNCTIONS="$TEST_DIR/functions.sh"
MOCK_BIN="$TEST_DIR/bin"
mkdir -p "$MOCK_BIN"
: > "$FUNCTIONS"

# Load only production functions under test; never run router startup code.
sed -n '/^urlencode() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^aliddns_ttl_default() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^enc() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^aliddns_ca_bundle_is_trusted() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^send_request() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^aliddns_hmac_sha1() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^aliddns_response_ok() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^aliddns_nvram_write_checked() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^aliddns_update_failed() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^aliddns_ipv4_valid() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^aliddns_ipv6_valid() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^aliddns_record_id_is_numeric() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^query_recordid() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^query_recordInfo() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^update_record() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^add_record() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^get_recordid() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^get_recordIP() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^arDdnsInfo() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
sed -n '/^arDdnsUpdate() {/,/^}/p' "$SOURCE" >> "$FUNCTIONS"
. "$FUNCTIONS"

# Run the real OpenSSL 3 helper in this fixture, not the firmware ROMFS path.
cc -std=gnu89 -Wall -Wextra -Werror "$SCRIPT_DIR/../src/aliddns-hmac-sha1.c" \
	-lcrypto -o "$TEST_DIR/aliddns-hmac-sha1"
aliddns_hmac_sha1() {
	"$TEST_DIR/aliddns-hmac-sha1"
}

mkdir -p "$TEST_DIR/ssl/certs"
chmod 755 "$TEST_DIR/ssl" "$TEST_DIR/ssl/certs"
ALIDDNS_CA_BUNDLE="$TEST_DIR/ssl/certs/ca-certificates.crt"
printf 'test CA bundle\\n' > "$ALIDDNS_CA_BUNDLE"
chmod 644 "$ALIDDNS_CA_BUNDLE"
CURL_ARGS_LOG="$TEST_DIR/curl-args.log"
CURL_CONFIG_LOG="$TEST_DIR/curl-config.log"
CURL_COUNT_FILE="$TEST_DIR/curl-count"
NVRAM_LOG="$TEST_DIR/nvram.log"
: > "$NVRAM_LOG"
export CURL_ARGS_LOG CURL_CONFIG_LOG CURL_COUNT_FILE NVRAM_LOG

LOGGER_LOG="$TEST_DIR/logger.log"
: > "$LOGGER_LOG"
logger() { printf '%s\n' "$*" >> "$LOGGER_LOG"; }
nvram() {
	[ "$1" = "set" ] || return 1
	shift
	printf '%s\n' "$*" >> "$NVRAM_LOG"
	nvram_key=${1%%=*}
	if [ "${FAIL_NVRAM_KEY:-}" = "$nvram_key" ]; then
		return "${FAIL_NVRAM_STATUS:-37}"
	fi
	return 0
}
sleep() { :; }
cat > "$MOCK_BIN/curl" <<'MOCK_CURL'
#!/bin/sh
printf '%s\n' "$@" > "$CURL_ARGS_LOG"
cat > "$CURL_CONFIG_LOG"
count=0
if [ -r "$CURL_COUNT_FILE" ]; then
	IFS= read -r count < "$CURL_COUNT_FILE"
fi
count=$((count + 1))
printf '%s\n' "$count" > "$CURL_COUNT_FILE"

case "$FAKE_SCENARIO" in
	transport-success)
		printf '%s\n' '{"RequestId":"transport"}' '200'
		;;
	certificate-failure|lookup-failure)
		echo "mock TLS verification failure" >&2
		exit 60
		;;
	http-failure)
		echo "mock HTTP failure" >&2
		exit 22
		;;
	redirect)
		printf '%s\n' '<html>redirect</html>' '302'
		;;
	update-api-error)
		if [ "$count" -eq 1 ]; then
			printf '%s\n' '{"RequestId":"query","RecordId":"123"}' '200'
		else
			printf '%s\n' '{"RequestId":"update","Code":"RequestThrottled"}' '200'
		fi
		;;
	update-spaced-success)
		if [ "$count" -eq 1 ]; then
			printf '%s\n' '{"RequestId" : "query", "RecordId" : "123"}' '200'
		else
			printf '%s\n' '{"RequestId" : "update"}' '200'
		fi
		;;
	info-spaced-success)
		if [ "$count" -eq 1 ]; then
			printf '%s\n' '{"RequestId" : "query", "RecordId" : "123"}' '200'
		else
			printf '%s\n' '{"RequestId" : "details", "Type" : "A", "Value" : "203.0.113.12"}' '200'
		fi
		;;
	update-success)
		if [ "$count" -eq 1 ]; then
			printf '%s\n' '{"RequestId":"query","RecordId":"123"}' '200'
		else
			printf '%s\n' '{"RequestId":"update"}' '200'
		fi
		;;
	add-success)
		if [ "$count" -lt 4 ]; then
			printf '%s\n' '{"RequestId":"query","DomainRecords":{"Record":[]}}' '200'
		else
			printf '%s\n' '{"RequestId":"add","RecordId":"456"}' '200'
		fi
		;;
	*)
		echo "unknown test scenario: $FAKE_SCENARIO" >&2
		exit 90
		;;
esac
MOCK_CURL
chmod 700 "$MOCK_BIN/curl"
PATH="$MOCK_BIN:$PATH"
export PATH

aliddns_ak="test-access-key"
aliddns_sk="test-access-secret"
timestamp="2026-11-12T16%3A30%3A00Z"
name="www"
domain="example.com"
name1="www"
domain_type="A"
IPv6=0
hostIP="203.0.113.9"
aliddns_ttl="600"

reset_scenario() {
	FAKE_SCENARIO="$1"
	export FAKE_SCENARIO
	unset FAIL_NVRAM_KEY FAIL_NVRAM_STATUS
	rm -f "$CURL_COUNT_FILE"
	: > "$NVRAM_LOG"
	: > "$LOGGER_LOG"
}
fail() {
	echo "AliDDNS API transport regression: FAIL: $1" >&2
	exit 1
}

# Empty TTLs use the historical default. Other NVRAM contents must not
# undergo shell word splitting or pathname expansion during the default check.
[ "$(aliddns_ttl_default "")" = "600" ] ||
	fail "empty provider TTL did not use the 600-second default"
[ "$(aliddns_ttl_default "*")" = "*" ] ||
	fail "wildcard TTL was expanded while applying the default"
[ "$(aliddns_ttl_default "600 300")" = "600 300" ] ||
	fail "spaced TTL was split while applying the default"
[ "$(aliddns_ttl_default "0")" = "0" ] ||
	fail "non-empty TTL was unexpectedly replaced"

# Encoding must preserve unreserved bytes and encode spaces, delimiters,
# backslashes, quotes and UTF-8 as RFC 3986 byte sequences.
encoded=$(enc 'a b/c+d=e&f%g~ quote\slash"')
[ "$encoded" = 'a%20b%2Fc%2Bd%3De%26f%25g~%20quote%5Cslash%22' ] ||
	fail "RFC 3986 encoder corrupted reserved characters or whitespace"
encoded=$(enc '测试')
[ "$encoded" = '%E6%B5%8B%E8%AF%95' ] ||
	fail "RFC 3986 encoder did not percent-encode UTF-8 bytes"
encoded=$(enc 'line
break')
[ "$encoded" = 'line%0Abreak' ] ||
	fail "RFC 3986 encoder did not preserve line-feed bytes"

# The request preserves its signed parameters but pins HTTPS, trust and endpoint.
reset_scenario transport-success
response="$(send_request "DescribeSubDomainRecords" "SignatureMethod=HMAC-SHA1&SignatureNonce=nonce&SignatureVersion=1.0&SubDomain=www.example.com&Timestamp=$timestamp&Type=A")" ||
	fail "valid HTTPS request failed"
[ "$response" = '{"RequestId":"transport"}' ] || fail "HTTP status trailer leaked into API body"
grep -Fqx -- '--fail' "$CURL_ARGS_LOG" || fail "curl is missing --fail"
grep -Fqx -- '--connect-timeout' "$CURL_ARGS_LOG" || fail "curl is missing a connect timeout"
grep -Fqx -- '5' "$CURL_ARGS_LOG" || fail "connect timeout is not five seconds"
grep -Fqx -- '--max-time' "$CURL_ARGS_LOG" || fail "curl is missing a total timeout"
grep -Fqx -- '20' "$CURL_ARGS_LOG" || fail "total timeout is not twenty seconds"
grep -Fqx -- '--proto' "$CURL_ARGS_LOG" || fail "curl is missing a protocol allowlist"
grep -Fqx -- '=https' "$CURL_ARGS_LOG" || fail "curl protocol allowlist is not HTTPS-only"
grep -Fqx -- '--cacert' "$CURL_ARGS_LOG" || fail "curl is missing the explicit trust bundle"
grep -Fqx -- "$ALIDDNS_CA_BUNDLE" "$CURL_ARGS_LOG" || fail "curl did not use the configured CA bundle"
grep -Fqx -- '--config' "$CURL_ARGS_LOG" || fail "curl is not reading config from stdin"
grep -Fqx -- '-' "$CURL_ARGS_LOG" || fail "curl config source is not stdin"
! grep -Fq 'AccessKeyId=' "$CURL_ARGS_LOG" || fail "AccessKeyId leaked into curl argv"
! grep -Fq 'Signature=' "$CURL_ARGS_LOG" || fail "HMAC signature leaked into curl argv"
expected_signing_input='GET&%2F&AccessKeyId%3Dtest-access-key%26Action%3DDescribeSubDomainRecords%26Format%3Djson%26SignatureMethod%3DHMAC-SHA1%26SignatureNonce%3Dnonce%26SignatureVersion%3D1.0%26SubDomain%3Dwww.example.com%26Timestamp%3D2026-11-12T16%253A30%253A00Z%26Type%3DA%26Version%3D2015-01-09'
expected_signature=$(printf '%s\000%s' 'test-access-secret&' "$expected_signing_input" | "$TEST_DIR/aliddns-hmac-sha1") ||
	fail "HMAC helper could not sign the expected canonical request"
expected_signature_url=$(enc "$expected_signature") || fail "signature URL encoding failed"
grep -Fqx "url = \"https://alidns.aliyuncs.com/?AccessKeyId=test-access-key&Action=DescribeSubDomainRecords&Format=json&SignatureMethod=HMAC-SHA1&SignatureNonce=nonce&SignatureVersion=1.0&SubDomain=www.example.com&Timestamp=2026-11-12T16%3A30%3A00Z&Type=A&Version=2015-01-09&Signature=$expected_signature_url\"" "$CURL_CONFIG_LOG" ||
	fail "signed URL was not passed unchanged through curl stdin"
! grep -Fqx -- '-k' "$CURL_ARGS_LOG" || fail "TLS verification bypass was enabled"
! grep -Fqx -- '-L' "$CURL_ARGS_LOG" || fail "credential-bearing request follows redirects"
! grep -Fqx -- '--location' "$CURL_ARGS_LOG" || fail "credential-bearing request follows redirects"
url="$(cat "$CURL_CONFIG_LOG")"
case "$url" in
	"url = \"https://alidns.aliyuncs.com/?AccessKeyId=test-access-key&Action=DescribeSubDomainRecords&Format=json&SignatureMethod=HMAC-SHA1&SignatureNonce=nonce&SignatureVersion=1.0&SubDomain=www.example.com&Timestamp=2026-11-12T16%3A30%3A00Z&Type=A&Version=2015-01-09&Signature=$expected_signature_url\"")
		;;
	*) fail "signed URL was not passed to curl through the fixed HTTPS config endpoint" ;;
esac

# Dynamic API fields are encoded as individual query values before signing.
# Separators, quotes and backslashes in NVRAM settings must not become query
# delimiters or curl config directives.
reset_scenario transport-success
aliddns_ak='test-access&key'
name='rec&RR=TXT "back\slash'
domain='example.com&DomainName=other'
query_recordid >/dev/null || fail "query failed with reserved characters in API fields"
grep -Fq 'AccessKeyId=test-access%26key' "$CURL_CONFIG_LOG" ||
	fail "AccessKeyId was not URL-encoded"
grep -Fq 'SubDomain=rec%26RR%3DTXT%20%22back%5Cslash.example.com%26DomainName%3Dother' "$CURL_CONFIG_LOG" ||
	fail "query subdomain was not URL-encoded as one value"

reset_scenario transport-success
name='*'
domain='example.com'
query_recordid >/dev/null || fail "wildcard query failed"
grep -Fq 'SubDomain=%2A.example.com' "$CURL_CONFIG_LOG" ||
	fail "wildcard record name was not encoded as %2A"

# Record IDs come from API responses; both request builders must reject
# non-decimal input before invoking curl.
reset_scenario transport-success
count_before="$(cat "$CURL_COUNT_FILE")"
if query_recordInfo '123&Action=Delete'; then
	fail "record-info request accepted a query-injecting record ID"
fi
if update_record '123&Action=Delete'; then
	fail "record-update request accepted a query-injecting record ID"
fi
if update_record '12x3'; then
	fail "record-update request accepted a non-numeric ID"
fi
[ "$(cat "$CURL_COUNT_FILE")" = "$count_before" ] ||
	fail "malformed record IDs reached curl"

reset_scenario transport-success
query_recordInfo '123456789' >/dev/null || fail "valid record ID was rejected"
grep -Fq 'RecordId=123456789' "$CURL_CONFIG_LOG" ||
	fail "valid numeric record ID was not retained"

reset_scenario add-success
aliddns_ak='test-access&key'
name='rec&RR=TXT "back\slash'
domain='example.com&DomainName=other'
aliddns_ttl='600&Type=TXT'
arDdnsUpdate || fail "new record update failed with reserved characters in API fields"
[ "$(cat "$CURL_COUNT_FILE")" -eq 4 ] || fail "reserved-character add flow used an unexpected number of requests"
grep -Fq 'AccessKeyId=test-access%26key' "$CURL_CONFIG_LOG" ||
	fail "add request AccessKeyId was not encoded"
grep -Fq 'DomainName=example.com%26DomainName%3Dother' "$CURL_CONFIG_LOG" ||
	fail "add request domain was not encoded"
grep -Fq 'RR=rec%26RR%3DTXT%20%22back%5Cslash' "$CURL_CONFIG_LOG" ||
	fail "add request record name was not encoded"
grep -Fq 'TTL=600%26Type%3DTXT' "$CURL_CONFIG_LOG" ||
	fail "add request TTL was not encoded"

reset_scenario update-success
aliddns_ak='test-access&key'
name='rec&RR=TXT "back\slash'
domain='example.com&DomainName=other'
aliddns_ttl='600&Type=TXT'
arDdnsUpdate || fail "existing record update failed with reserved characters in API fields"
grep -Fq 'RR=rec%26RR%3DTXT%20%22back%5Cslash' "$CURL_CONFIG_LOG" ||
	fail "update request record name was not encoded"
grep -Fq 'TTL=600%26Type%3DTXT' "$CURL_CONFIG_LOG" ||
	fail "update request TTL was not encoded"

# Restore ordinary fixture values for subsequent API response tests.
aliddns_ak='test-access-key'
name='www'
domain='example.com'
aliddns_ttl='600'

# Config delimiters must not let a NVRAM/API value inject another curl directive.
count_before="$(cat "$CURL_COUNT_FILE")"
if send_request "DescribeSubDomainRecords" "SubDomain=bad
url = \"http://attacker.invalid/"; then
	fail "curl config newline injection was accepted"
fi
[ "$(cat "$CURL_COUNT_FILE")" = "$count_before" ] || fail "curl ran for a config-injection request"

# Missing, empty, non-regular or symlinked trust anchors fail before curl is invoked.
count_before="$(cat "$CURL_COUNT_FILE")"
rm -f "$ALIDDNS_CA_BUNDLE"
if send_request "DescribeSubDomainRecords" "SignatureNonce=nonce"; then
	fail "request succeeded without a readable CA bundle"
fi
[ "$(cat "$CURL_COUNT_FILE")" = "$count_before" ] || fail "curl ran despite the missing CA bundle"

: > "$ALIDDNS_CA_BUNDLE"
if send_request "DescribeSubDomainRecords" "SignatureNonce=nonce"; then
	fail "request succeeded with an empty CA bundle"
fi
[ "$(cat "$CURL_COUNT_FILE")" = "$count_before" ] || fail "curl ran with an empty CA bundle"

rm -f "$ALIDDNS_CA_BUNDLE"
mkdir "$ALIDDNS_CA_BUNDLE"
if send_request "DescribeSubDomainRecords" "SignatureNonce=nonce"; then
	fail "request succeeded with a directory as the CA bundle"
fi
[ "$(cat "$CURL_COUNT_FILE")" = "$count_before" ] || fail "curl ran with a directory as the CA bundle"
rmdir "$ALIDDNS_CA_BUNDLE"

printf 'attacker-controlled CA bundle\\n' > "$TEST_DIR/untrusted-ca-bundle.crt"
ln -s "$TEST_DIR/untrusted-ca-bundle.crt" "$ALIDDNS_CA_BUNDLE"
[ -r "$ALIDDNS_CA_BUNDLE" ] && [ -f "$ALIDDNS_CA_BUNDLE" ] ||
	fail "symlink fixture does not resolve to a readable regular file"
if send_request "DescribeSubDomainRecords" "SignatureNonce=nonce"; then
	fail "request succeeded with a readable symlinked CA bundle"
fi
[ "$(cat "$CURL_COUNT_FILE")" = "$count_before" ] || fail "curl ran with a symlinked CA bundle"

rm -f "$ALIDDNS_CA_BUNDLE"
printf 'test CA bundle\\n' > "$ALIDDNS_CA_BUNDLE"

# The CA leaf and both parent directories must retain trusted metadata.
chmod 666 "$ALIDDNS_CA_BUNDLE"
if send_request "DescribeSubDomainRecords" "SignatureNonce=nonce"; then
	fail "request succeeded with a group/world-writable CA bundle"
fi
[ "$(cat "$CURL_COUNT_FILE")" = "$count_before" ] || fail "curl ran with a writable CA bundle"
chmod 644 "$ALIDDNS_CA_BUNDLE"

printf 'hard-linked CA bundle\\n' > "$TEST_DIR/hardlink-target.crt"
rm -f "$ALIDDNS_CA_BUNDLE"
ln "$TEST_DIR/hardlink-target.crt" "$ALIDDNS_CA_BUNDLE"
if send_request "DescribeSubDomainRecords" "SignatureNonce=nonce"; then
	fail "request succeeded with a hard-linked CA bundle"
fi
[ "$(cat "$CURL_COUNT_FILE")" = "$count_before" ] || fail "curl ran with a hard-linked CA bundle"

rm -f "$ALIDDNS_CA_BUNDLE"
printf 'test CA bundle\\n' > "$ALIDDNS_CA_BUNDLE"
chmod 644 "$ALIDDNS_CA_BUNDLE"
chmod 777 "$TEST_DIR/ssl/certs"
if send_request "DescribeSubDomainRecords" "SignatureNonce=nonce"; then
	fail "request succeeded with a group/world-writable CA directory"
fi
[ "$(cat "$CURL_COUNT_FILE")" = "$count_before" ] || fail "curl ran with a writable CA directory"
chmod 755 "$TEST_DIR/ssl/certs"

# A parent-directory symlink is rejected even when the leaf resolves to a readable file.
mkdir -p "$TEST_DIR/external-certs"
printf 'external CA bundle\\n' > "$TEST_DIR/external-certs/ca-certificates.crt"
rm -rf "$TEST_DIR/ssl/certs"
ln -s "$TEST_DIR/external-certs" "$TEST_DIR/ssl/certs"
[ -r "$ALIDDNS_CA_BUNDLE" ] && [ -f "$ALIDDNS_CA_BUNDLE" ] ||
	fail "parent symlink fixture does not resolve to a readable regular file"
if send_request "DescribeSubDomainRecords" "SignatureNonce=nonce"; then
	fail "request succeeded with a symlinked CA parent directory"
fi
[ "$(cat "$CURL_COUNT_FILE")" = "$count_before" ] || fail "curl ran with a symlinked CA parent directory"

rm "$TEST_DIR/ssl/certs"
mkdir -m 755 "$TEST_DIR/ssl/certs"
printf 'test CA bundle\\n' > "$ALIDDNS_CA_BUNDLE"
chmod 644 "$ALIDDNS_CA_BUNDLE"

# TLS validation failures, HTTP errors and redirects remain failures.
reset_scenario certificate-failure
if send_request "DescribeSubDomainRecords" "SignatureNonce=nonce"; then
	fail "certificate verification failure was reported as success"
fi
reset_scenario http-failure
if send_request "DescribeSubDomainRecords" "SignatureNonce=nonce"; then
	fail "HTTP error was reported as success"
fi
reset_scenario redirect
if send_request "DescribeSubDomainRecords" "SignatureNonce=nonce"; then
	fail "non-2xx redirect response was reported as success"
fi

# Query transport failures are not confused with an empty record set.
reset_scenario lookup-failure
if arDdnsUpdate; then
	fail "record update succeeded after all lookups failed"
fi
[ "$(cat "$CURL_COUNT_FILE")" -eq 3 ] || fail "failed lookup did not stop after three bounded attempts"
! grep -Fq 'aliddns_record_id=' "$NVRAM_LOG" || fail "failed lookup published a record ID"
grep -Fq 'aliddns_last_act=' "$NVRAM_LOG" && grep -Fq '更新失败' "$NVRAM_LOG" ||
	fail "failed lookup did not publish a failure status"

# Failure-state persistence errors must not be hidden by the original update
# failure (for example, a DNS lookup error).
reset_scenario lookup-failure
FAIL_NVRAM_KEY=aliddns_last_act
FAIL_NVRAM_STATUS=37
export FAIL_NVRAM_KEY FAIL_NVRAM_STATUS
persist_status=0
arDdnsUpdate || persist_status=$?
[ "$persist_status" -eq 37 ] || fail "failed-state NVRAM error was hidden by the lookup failure"
grep -Fq 'NVRAM write failed for aliddns_last_act (status=37)' "$LOGGER_LOG" ||
	fail "failed-state NVRAM writer error was not logged"
grep -Fq '更新失败状态未能保存 (status=37)' "$LOGGER_LOG" ||
	fail "failure-state persistence error was not associated with the update failure"

# HTTP 200 API error payloads are not successful updates.
reset_scenario update-api-error
if arDdnsUpdate; then
	fail "API-level update error was reported as success"
fi
[ "$(cat "$CURL_COUNT_FILE")" -eq 2 ] || fail "update path made an unexpected number of requests"
! grep -Fq 'aliddns_record_id=123' "$NVRAM_LOG" || fail "failed update published success state"
grep -Fq '更新失败' "$NVRAM_LOG" || fail "API-level update failure was not reported"

reset_scenario update-success
arDdnsUpdate || fail "successful update response was rejected"
[ "$(cat "$CURL_COUNT_FILE")" -eq 2 ] || fail "successful update made an unexpected number of requests"
grep -Fqx 'aliddns_record_id=123' "$NVRAM_LOG" || fail "successful update did not save the record ID"
grep -Fq '成功更新：203.0.113.9' "$NVRAM_LOG" || fail "successful update status was not published"

# A successful provider response is not a local success until both pieces
# of UI/state metadata are actually persisted.
reset_scenario update-success
FAIL_NVRAM_KEY=aliddns_record_id
FAIL_NVRAM_STATUS=37
export FAIL_NVRAM_KEY FAIL_NVRAM_STATUS
persist_status=0
arDdnsUpdate || persist_status=$?
[ "$persist_status" -eq 37 ] || fail "record-ID NVRAM failure was hidden"
grep -Fqx 'aliddns_record_id=123' "$NVRAM_LOG" || fail "failed record-ID persistence was not attempted"
! grep -Fq 'aliddns_last_act=' "$NVRAM_LOG" || fail "last-action success state was published after record-ID failure"
! grep -Fq '成功更新：' "$LOGGER_LOG" || fail "record-ID persistence failure was logged as a complete success"

reset_scenario update-success
FAIL_NVRAM_KEY=aliddns_last_act
FAIL_NVRAM_STATUS=37
export FAIL_NVRAM_KEY FAIL_NVRAM_STATUS
persist_status=0
arDdnsUpdate || persist_status=$?
[ "$persist_status" -eq 37 ] || fail "last-action NVRAM failure was hidden"
grep -Fqx 'aliddns_record_id=123' "$NVRAM_LOG" || fail "record-ID persistence was skipped"
grep -Fq 'aliddns_last_act=' "$NVRAM_LOG" || fail "failed last-action persistence was not attempted"
! grep -Fq '成功更新：' "$LOGGER_LOG" || fail "last-action persistence failure was logged as a complete success"

reset_scenario add-success
FAIL_NVRAM_KEY=aliddns_record_id
FAIL_NVRAM_STATUS=37
export FAIL_NVRAM_KEY FAIL_NVRAM_STATUS
persist_status=0
arDdnsUpdate || persist_status=$?
[ "$persist_status" -eq 37 ] || fail "new-record ID persistence failure was hidden"
[ "$(cat "$CURL_COUNT_FILE")" -eq 4 ] || fail "new-record persistence scenario did not complete the expected API flow"
! grep -Fq 'aliddns_last_act=' "$NVRAM_LOG" || fail "new-record success state was published after record-ID failure"
! grep -Fq '成功更新：' "$LOGGER_LOG" || fail "new-record persistence failure was logged as a complete success"

# JSON whitespace around separators must not turn an existing record into
# an empty lookup (which could otherwise create a duplicate DNS record).
reset_scenario update-spaced-success
arDdnsUpdate || fail "existing record with spaced JSON separators was not updated"
[ "$(cat "$CURL_COUNT_FILE")" -eq 2 ] || fail "spaced RecordId lookup incorrectly attempted record creation"
grep -Fqx 'aliddns_record_id=123' "$NVRAM_LOG" ||
	fail "spaced RecordId was not extracted and published"

reset_scenario info-spaced-success
domain="example.com"
name="www"
IPv6=0
spaced_record_ip="$(arDdnsInfo "example.com www")" ||
	fail "record detail with spaced JSON separators was rejected"
[ "$spaced_record_ip" = "203.0.113.12" ] ||
	fail "spaced Type/Value fields were not extracted correctly"
[ "$(cat "$CURL_COUNT_FILE")" -eq 2 ] ||
	fail "spaced record detail used an unexpected number of requests"

# A valid empty AliDNS result is not the same as a failed lookup.
reset_scenario add-success
name="www"
domain="example.com"
if arDdnsInfo; then
	fail "empty record set was reported as an existing address"
else
	info_status=$?
fi
[ "$info_status" -eq 2 ] || fail "valid empty record set did not return the dedicated status"
[ "$(cat "$CURL_COUNT_FILE")" -eq 1 ] || fail "empty record check made an unexpected number of requests"

# AddDomainRecord is attempted only after valid, successful empty-record reads.
reset_scenario add-success
aliddns_record_id=""
arDdnsUpdate || fail "new record flow failed"
[ "$(cat "$CURL_COUNT_FILE")" -eq 4 ] || fail "new record flow did not use three reads and one add"
grep -Fqx 'aliddns_record_id=456' "$NVRAM_LOG" || fail "new record ID was not published"

echo "AliDDNS HTTPS-only request, CA verification, timeout and HTTP-status regression: PASS"
echo "AliDDNS API failure propagation and update publication regression: PASS"
