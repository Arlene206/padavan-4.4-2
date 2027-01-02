#!/bin/sh

# Resolve OpenSSL only from trusted firmware/Entware locations.
# Never let a caller-controlled PATH select a privileged crypto executable.
if [ -x /usr/bin/openssl ]; then
  OPENSSL=/usr/bin/openssl
elif [ -x /opt/bin/openssl ]; then
  OPENSSL=/opt/bin/openssl
else
  echo "Unable to find the 'openssl' executable!"
  echo "Please install 'openssl-util' package from Entware."
  exit 1
fi

umask 0077

## path to openvpn binary
OPENVPN=/usr/sbin/openvpn
## CA cert valid, days
CA_DAYS=3653
## default value for certs valid period, days
CERT_DAYS=365
## cert and key file names
CA_CRT=ca.crt
CA_KEY=ca.key
SERVER_KEY=server.key
SERVER_CRT=server.crt
CLIENT_KEY=client.key
CLIENT_CRT=client.crt
TA_KEY=ta.key
STC2_KEY=stc2.key
ECPARAM=ecparam.pem
## number of bits to use when generate new key
RSA_BITS=2048
## number of bits for prime
DH_BITS=2048
## CA common name
CA_CN="OpenVPN CA"
## temp config file with cert extensions
SSL_EXT_FILE=/etc/ssl/openssl_ext1.cnf
## certs storage path
CRT_PATH=/etc/storage/openvpn
CRT_PATH_SRV="$CRT_PATH/server"
if [ -z "$CRT_PATH_CLI" ] ; then
  CRT_PATH_CLI="$CRT_PATH/client"
fi

# Certificate signatures must use SHA-256; never silently downgrade to SHA-1.
if "$OPENSSL" list -1 --digest-commands 2>&1 | grep -qx 'sha256'; then
  DGST_ALG="-sha256"
else
  echo "Error: OpenSSL lacks the required SHA-256 digest; refusing weak SHA-1 certificates" >&2
  exit 1
fi

func_help() {
  local BOLD="echo -ne \\033[1m"
  local NORM="echo -ne \\033[0m"
  echo >&2
  echo "Create certificates for OpenVPN client/server. For more info see:" >&2
  echo "http://openvpn.net/index.php/open-source/documentation/howto.html" >&2
  echo "https://code.google.com/p/rt-n56u/wiki/HowToConfigureOpenvpnServer" >&2
  echo >&2
  echo "`$BOLD`Usage:`$NORM` $0 command [ args ]" >&2
  echo >&2
  echo "    `$BOLD`commands:`$NORM` [ server, client, client_csr, client_sign ]" >&2
  echo >&2
  echo "    `$BOLD`server`$NORM` [ -n `$BOLD`common_name`$NORM` ] [ -b `$BOLD`rsa_bits/ec_name`$NORM` ] [ -d `$BOLD`days_valid`$NORM` ]" >&2
  echo "           The following files for OpenVPN server are created:" >&2
  echo "           - root CA key and certificate" >&2
  echo "           - server key and certificate" >&2
  echo "           - Diffie-Hellman parameters key" >&2
  echo "           - TLS-Auth HMAC signature key" >&2
  echo "           `$BOLD`Note:`$NORM` $CA_CRT and ${TA_KEY}(if TLS-Auth or TLS-Crypt is used) should be sent to clients." >&2
  echo >&2
  echo "    `$BOLD`client`$NORM` -n `$BOLD`common_name`$NORM` [ -b `$BOLD`rsa_bits/ec_name`$NORM` ] [ -d `$BOLD`days_valid`$NORM` ]" >&2
  echo "           Create both client key and sign it on server side. It is not quite correct," >&2
  echo "           but it saves time if you administer both server and client devices." >&2
  echo >&2
  echo "    `$BOLD`client_csr`$NORM` -n `$BOLD`common_name`$NORM` [ -b `$BOLD`rsa_bits/ec_name`$NORM` ]" >&2
  echo "           The following files for OpenVPN client are created:" >&2
  echo "           - client key" >&2
  echo "           - certificate signing request (client.csr)" >&2
  echo "           `$BOLD`Note:`$NORM` This request should be signed with OpenVPN server CA certificate." >&2
  echo >&2
  echo "    `$BOLD`client_sign`$NORM` -f `$BOLD`csr_file_path`$NORM` [ -d `$BOLD`days_valid`$NORM` ]" >&2
  echo "           Create client certificate." >&2
  echo >&2
  echo "    `$BOLD`ssl_view`$NORM` -f `$BOLD`crt/csr_file_path`$NORM`" >&2
  echo "           Allows you to see the contents of the requests or certificates using the" >&2
  echo "           `$BOLD`openssl`$NORM` utility." >&2
  echo >&2
  echo >&2
  echo "`$BOLD`Example:`$NORM`" >&2
  echo "  If you are new to OpenVPN but want to connect server and client," >&2
  echo "  you can create certificates using:" >&2
  echo "    `$BOLD`$0 server`$NORM`" >&2
  echo "    `$BOLD`$0 client -n client1`$NORM`" >&2
  echo "  Then copy the following files to client:" >&2
  echo "    `$BOLD`$CA_CRT`$NORM`, `$BOLD`$TA_KEY`$NORM` from `$BOLD`$CRT_PATH_SRV`$NORM`" >&2
  echo "    `$BOLD`$CLIENT_KEY`$NORM`, `$BOLD`$CLIENT_CRT`$NORM` from `$BOLD`$CRT_PATH_CLI`$NORM`" >&2
  echo >&2
  exit 1
}

ACTION=$1
shift
case "$ACTION" in
  client) ;;
  client_csr) ;;
  client_sign) ;;
  server) ;;
  ssl_view) ;;
  *) func_help ;;
esac

[ $(( $# % 2 )) -ne 0 ] && func_help

while [ $# -gt 0 ] ; do
  case "$1" in
    -b) RSA_BITS=$2   ; shift 2 ;;
    -d) CERT_DAYS=$2  ; shift 2 ;;
    -n) CN=$2         ; shift 2 ;;
    -f) CSR_PATH=$2   ; shift 2 ;;
    -s) CRL_SERIAL=$2 ; shift 2 ;;
     *) func_help     ;;
  esac
done

# Numeric RSA sizes must be canonical 2048..8192-bit values. Named EC/Ed
# algorithms remain supported by the existing -b interface.
case "$RSA_BITS" in
  [0-9]*)
    case "$RSA_BITS" in
      *[!0-9]*)
        echo "Error: RSA key size must be a decimal integer from 2048 to 8192" >&2
        exit 1
        ;;
    esac
    if [ "${#RSA_BITS}" -ne 4 ] ||
       [ "$RSA_BITS" -lt 2048 ] || [ "$RSA_BITS" -gt 8192 ]; then
      echo "Error: RSA key size must be between 2048 and 8192 bits" >&2
      exit 1
    fi
    ;;
esac
# Keep direct script invocations within the same lifetime policy used by
# the router's client-profile export path. Bound the digit count before
# numeric comparison so an oversized argument cannot overflow shell test.
case "$CERT_DAYS" in
  ''|0|0*|*[!0-9]*)
    echo "Error: certificate lifetime must be a decimal integer from 1 to 36500 days" >&2
    exit 1
    ;;
esac
if [ "${#CERT_DAYS}" -gt 5 ] || [ "$CERT_DAYS" -gt 36500 ]; then
  echo "Error: certificate lifetime must be between 1 and 36500 days" >&2
  exit 1
fi


# Validate every directory component before a privileged certificate writer
# traverses it. Root-owned sticky ancestors such as /tmp are allowed; other
# group/world-writable directories are not.
func_validate_trusted_directory_path() {
  local path current rest component uid metadata owner mode

  path=$1
  case "$path" in
    /*) ;;
    *) echo "Error: certificate directory path must be absolute: $path" >&2; return 1 ;;
  esac
  case "$path" in */) path=${path%/} ;; esac
  uid=$(id -u) || return $?
  current=/
  rest=${path#/}
  while [ -n "$rest" ]; do
    case "$rest" in
      */*) component=${rest%%/*}; rest=${rest#*/} ;;
      *) component=$rest; rest= ;;
    esac
    case "$component" in
      ''|.|..) echo "Error: invalid certificate directory component: $path" >&2; return 1 ;;
    esac
    current="${current%/}/$component"
    if [ -L "$current" ] || [ ! -d "$current" ]; then
      echo "Error: certificate directory is missing or symlinked: $current" >&2
      return 1
    fi
    metadata=$(stat -c '%u %a' "$current") || {
      echo "Error: cannot inspect certificate directory: $current" >&2
      return 1
    }
    set -- $metadata
    if [ "$#" -ne 2 ]; then
      echo "Error: malformed certificate directory metadata: $current" >&2
      return 1
    fi
    owner=$1
    mode=$((0$2))
    if [ "$owner" != "$uid" ] && [ "$owner" != "0" ]; then
      echo "Error: untrusted certificate directory owner: $current" >&2
      return 1
    fi
    if [ $((mode & 0022)) -ne 0 ] &&
       { [ "$owner" != "0" ] || [ $((mode & 01000)) -eq 0 ]; }; then
      echo "Error: writable certificate directory is not protected: $current" >&2
      return 1
    fi
  done
  return 0
}

# Create missing certificate-store components one at a time. Never let mkdir
# -p follow a pre-planted symlink in an ancestor.
func_ensure_trusted_directory_path() {
  local path current rest component

  path=$1
  case "$path" in
    /*) ;;
    *) echo "Error: certificate directory path must be absolute: $path" >&2; return 1 ;;
  esac
  case "$path" in */) path=${path%/} ;; esac
  current=/
  rest=${path#/}
  while [ -n "$rest" ]; do
    case "$rest" in
      */*) component=${rest%%/*}; rest=${rest#*/} ;;
      *) component=$rest; rest= ;;
    esac
    case "$component" in
      ''|.|..) echo "Error: invalid certificate directory component: $path" >&2; return 1 ;;
    esac
    current="${current%/}/$component"
    if [ -L "$current" ]; then
      echo "Error: refusing symlinked certificate directory: $current" >&2
      return 1
    fi
    if [ ! -e "$current" ]; then
      if ! mkdir -m 755 "$current"; then
        if [ -L "$current" ] || [ ! -d "$current" ]; then
          echo "Error: cannot create certificate directory: $current" >&2
          return 1
        fi
      fi
    fi
    func_validate_trusted_directory_path "$current" || return $?
  done
  return 0
}

# OpenSSL and OpenVPN write by pathname. Reject symlinks, special files,
# foreign-owned files and hard links before any privileged output or chmod.
func_validate_private_output_directory() {
  local directory uid metadata owner mode

  directory=$1
  func_validate_trusted_directory_path "$directory" || return $?
  uid=$(id -u) || return $?
  metadata=$(stat -c '%u %a' "$directory") || return $?
  set -- $metadata
  if [ "$#" -ne 2 ] || [ "$1" != "$uid" ]; then
    echo "Error: certificate output directory is not owned by the writer: $directory" >&2
    return 1
  fi
  owner=$1
  mode=$((0$2))
  if [ $((mode & 0022)) -ne 0 ]; then
    echo "Error: certificate output directory is group/world writable: $directory" >&2
    return 1
  fi
  return 0
}

func_validate_write_target() {
  local target parent base uid metadata owner links mode

  target=$1
  [ -n "$target" ] || return 1
  case "$target" in
    */*)
      parent=${target%/*}
      base=${target##*/}
      [ -n "$parent" ] || parent=/
      ;;
    *)
      parent=$PWD
      base=$target
      ;;
  esac
  case "$base" in ''|.|..) return 1 ;; esac
  case "$parent" in
    /*) ;;
    *) parent="$PWD/$parent" ;;
  esac
  case "${2:-output}" in
    input)
      func_validate_trusted_directory_path "$parent" || return $?
      ;;
    output)
      func_validate_private_output_directory "$parent" || return $?
      ;;
    *)
      echo "Error: invalid certificate path validation mode" >&2
      return 1
      ;;
  esac
  if [ -L "$target" ]; then
    echo "Error: refusing symlinked certificate output: $target" >&2
    return 1
  fi
  if [ -e "$target" ]; then
    if [ ! -f "$target" ]; then
      echo "Error: refusing non-regular certificate output: $target" >&2
      return 1
    fi
    uid=$(id -u) || return $?
    metadata=$(stat -c '%u %h %a' "$target") || {
      echo "Error: cannot inspect certificate output: $target" >&2
      return 1
    }
    set -- $metadata
    if [ "$#" -ne 3 ]; then
      echo "Error: malformed certificate output metadata: $target" >&2
      return 1
    fi
    owner=$1
    links=$2
    mode=$((0$3))
    if [ "$owner" != "$uid" ] || [ "$links" != "1" ] ||
       [ $((mode & 0022)) -ne 0 ]; then
      echo "Error: untrusted owner, link count or mode for certificate output: $target" >&2
      return 1
    fi
  fi
  return 0
}

func_validate_existing_file() {
  func_validate_write_target "$1" "${2:-output}" || return $?
  if [ ! -f "$1" ] || [ ! -s "$1" ]; then
    echo "Error: required certificate input is missing, empty or unsafe: $1" >&2
    return 1
  fi
  return 0
}

# Resolve an external applet from PATH without ash's optional command builtin.
func_command_available() {
  local lookup_name lookup_path lookup_dir lookup_more
  [ "$#" -eq 1 ] || return 2
  lookup_name=$1
  case "$lookup_name" in ''|*/*|*[!A-Za-z0-9_.+-]*) return 2 ;; esac
  lookup_path=${PATH-}
  while :; do
    case "$lookup_path" in
      *:*)
        lookup_dir=${lookup_path%%:*}
        lookup_path=${lookup_path#*:}
        lookup_more=1
        ;;
      *)
        lookup_dir=$lookup_path
        lookup_more=0
        ;;
    esac
    [ -n "$lookup_dir" ] || lookup_dir=.
    if [ -f "$lookup_dir/$lookup_name" ] && [ -x "$lookup_dir/$lookup_name" ]; then
      return 0
    fi
    [ "$lookup_more" -eq 1 ] || break
  done
  return 127
}
func_run_cert_action_locked() {
  local lock_file lock_uid lock_info lock_owner lock_links lock_mode
  local saved_status unlock_status attempt

  func_ensure_trusted_directory_path "$CRT_PATH" || return $?
  lock_file="$CRT_PATH/.cert-generation.lock"
  lock_uid=$(id -u) || return $?

  if [ -L "$lock_file" ] || { [ -e "$lock_file" ] && [ ! -f "$lock_file" ]; }; then
    echo "Error: refusing unsafe OpenVPN certificate lock: $lock_file" >&2
    return 1
  fi

  if [ ! -e "$lock_file" ]; then
    (umask 077; set -C; : > "$lock_file") 2>/dev/null || {
      if [ -L "$lock_file" ] || [ ! -f "$lock_file" ]; then
        echo "Error: cannot create OpenVPN certificate lock: $lock_file" >&2
        return 1
      fi
    }
  fi

  if [ -L "$lock_file" ] || [ ! -f "$lock_file" ]; then
    echo "Error: OpenVPN certificate lock is not a regular file: $lock_file" >&2
    return 1
  fi
  lock_info=$(stat -c '%u %h %a' "$lock_file") || return $?
  set -- $lock_info
  if [ "$#" -ne 3 ]; then
    echo "Error: malformed OpenVPN certificate lock metadata: $lock_file" >&2
    return 1
  fi
  lock_owner=$1
  lock_links=$2
  lock_mode=$((0$3))
  if [ "$lock_owner" != "$lock_uid" ] || [ "$lock_links" != 1 ] ||
     [ $((lock_mode & 0022)) -ne 0 ]; then
    echo "Error: untrusted OpenVPN certificate lock owner, links or mode: $lock_file" >&2
    return 1
  fi
  if ! chmod 600 "$lock_file"; then
    echo "Error: cannot protect OpenVPN certificate lock: $lock_file" >&2
    return 1
  fi
  if [ "$(stat -c '%a' "$lock_file")" != 600 ]; then
    echo "Error: OpenVPN certificate lock is not private: $lock_file" >&2
    return 1
  fi
  if ! func_command_available flock; then
    echo "Error: flock is required to serialize OpenVPN certificate generation" >&2
    return 1
  fi
  exec 9>>"$lock_file" || return $?

  attempt=0
  while [ "$attempt" -le 10 ]; do
    if flock -n 9 2>/dev/null; then
      break
    fi
    if [ "$attempt" -eq 10 ]; then
      exec 9>&-
      echo "Error: timed out waiting for the OpenVPN certificate lock" >&2
      return 1
    fi
    if sleep 1; then :; else
      saved_status=$?
      exec 9>&-
      return "$saved_status"
    fi
    attempt=$((attempt + 1))
  done

  if eval "$ACTION"; then
    saved_status=0
  else
    saved_status=$?
  fi
  if flock -u 9 2>/dev/null; then
    unlock_status=0
  else
    unlock_status=$?
  fi
  exec 9>&-
  if [ "$saved_status" -ne 0 ]; then
    return "$saved_status"
  fi
  if [ "$unlock_status" -ne 0 ]; then
    echo "Error: cannot release OpenVPN certificate lock (status=$unlock_status)" >&2
    return "$unlock_status"
  fi
  return 0
}

# A CA key may be reused by the standalone client_sign command without
# passing through make_cert(). Repair legacy readable modes before OpenSSL
# opens the private key, and verify chmod actually established mode 0600.
func_protect_private_key() {
  local key_path key_mode key_status

  key_path=$1
  func_validate_existing_file "$key_path" || return $?
  if chmod 600 "$key_path"; then :; else
    key_status=$?
    echo "Error: cannot protect private key $key_path (status=$key_status)" >&2
    return "$key_status"
  fi
  key_mode=$(stat -c '%a' "$key_path") || {
    key_status=$?
    echo "Error: cannot verify private-key permissions for $key_path" >&2
    return "$key_status"
  }
  if [ "$key_mode" != "600" ]; then
    echo "Error: private key is not mode 0600 after protection: $key_path ($key_mode)" >&2
    return 1
  fi
  return 0
}

write_ext_cfs() {
  local stage_dir stage_file stage_status

  func_validate_write_target "$SSL_EXT_FILE" || return $?
  if func_create_certificate_stage_dir "$SSL_EXT_FILE"; then
    stage_dir=$certificate_stage_dir
  else
    return $?
  fi
  stage_file="$stage_dir/openssl_ext.cnf"

  # Never truncate the last-good extension file before the replacement is
  # complete. The private sibling directory keeps the final rename atomic.
  if cat > "$stage_file" << EOF
[ server ]
extendedKeyUsage=serverAuth
keyUsage=critical,digitalSignature,keyEncipherment
[ client ]
extendedKeyUsage=clientAuth
keyUsage=critical,digitalSignature
EOF
  then
    :
  else
    stage_status=$?
    if func_cleanup_certificate_stage "$stage_file" "$stage_dir"; then :; else
      echo "Error: cannot clean failed extension-file staging directory $stage_dir" >&2
    fi
    return "$stage_status"
  fi

  if [ ! -s "$stage_file" ]; then
    if func_cleanup_certificate_stage "$stage_file" "$stage_dir"; then :; else
      echo "Error: cannot clean empty extension-file staging directory $stage_dir" >&2
    fi
    echo "Error: extension-file generator produced no output" >&2
    return 1
  fi
  if chmod 600 "$stage_file"; then
    :
  else
    stage_status=$?
    if func_cleanup_certificate_stage "$stage_file" "$stage_dir"; then :; else
      echo "Error: cannot clean extension-file staging directory $stage_dir" >&2
    fi
    echo "Error: cannot protect staged OpenVPN extension file (status=$stage_status)" >&2
    return "$stage_status"
  fi

  # Revalidate immediately before replacing the destination. A successful
  # rename replaces the leaf itself and never follows a symlink target.
  if func_validate_write_target "$SSL_EXT_FILE"; then
    :
  else
    stage_status=$?
    if func_cleanup_certificate_stage "$stage_file" "$stage_dir"; then :; else
      echo "Error: cannot clean extension-file staging directory $stage_dir" >&2
    fi
    return "$stage_status"
  fi
  if mv -fT "$stage_file" "$SSL_EXT_FILE"; then
    :
  else
    stage_status=$?
    if func_cleanup_certificate_stage "$stage_file" "$stage_dir"; then :; else
      echo "Error: cannot clean extension-file staging directory $stage_dir" >&2
    fi
    echo "Error: cannot atomically publish OpenVPN extension file (status=$stage_status)" >&2
    return "$stage_status"
  fi

  if func_cleanup_certificate_stage "" "$stage_dir"; then
    :
  else
    stage_status=$?
    echo "Error: extension file was published but staging cleanup failed (status=$stage_status)" >&2
    return "$stage_status"
  fi
  return 0
}

echo_done() {
  echo -e " *\033[60G [ done ]"
}

echo_process() {
  echo -ne " + $@\r"
}

make_cert() {
  local CA_TRUE="" key_status req_status key_bits key_path
  local key_is_staged=0 key_target_identity current_key_identity
  local key_stage_dir key_stage_file
  local request_stage_dir request_stage_file target_mode target_identity current_identity
  func_validate_write_target "$1" || return $?
  func_validate_write_target "$2" || return $?

  key_target_identity=absent
  if [ -e "$1" ] || [ -L "$1" ]; then
    key_target_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' "$1") || {
      key_status=$?
      echo "Error: cannot snapshot private-key destination $1 (status=$key_status)" >&2
      return "$key_status"
    }
  fi

  target_mode=600
  target_identity=absent
  if [ -e "$2" ] || [ -L "$2" ]; then
    target_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' "$2") || {
      req_status=$?
      echo "Error: cannot snapshot certificate request destination $2 (status=$req_status)" >&2
      return "$req_status"
    }
    target_mode=$(stat -c '%a' "$2") || {
      req_status=$?
      echo "Error: cannot read certificate request destination mode $2 (status=$req_status)" >&2
      return "$req_status"
    }
  fi
  [ "${7:-}" = "ca" ] && CA_TRUE="-x509"

  if [ ! -s "$1" ]; then
    echo_process "Creating private key: $1"
    if func_create_certificate_stage_dir "$1"; then
      key_stage_dir=$certificate_stage_dir
    else
      key_status=$?
      echo "Error: cannot create private-key staging directory (status=$key_status)" >&2
      return "$key_status"
    fi
    key_stage_file="$key_stage_dir/private-key"
    key_is_staged=1
    key_path=$key_stage_file

    case "$4" in
      [bpsw]*)
        if "$OPENSSL" ecparam -name "$4" -genkey -out "$key_path"; then :; else
          key_status=$?
          func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
          echo "Error: private key generation failed for $1 (status=$key_status)" >&2
          return "$key_status"
        fi ;;
      ed*)
        if "$OPENSSL" genpkey -algorithm "$4" -out "$key_path"; then :; else
          key_status=$?
          func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
          echo "Error: private key generation failed for $1 (status=$key_status)" >&2
          return "$key_status"
        fi ;;
      [1-9]*)
        if "$OPENSSL" genrsa -out "$key_path" "$4"; then :; else
          key_status=$?
          func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
          echo "Error: private key generation failed for $1 (status=$key_status)" >&2
          return "$key_status"
        fi ;;
      *)
        func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
        echo "Error: unsupported private key type: $4" >&2
        return 1
        ;;
    esac
    if [ ! -s "$key_path" ]; then
      func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
      echo "Error: private key generator produced no key for $1" >&2
      return 1
    fi
  else
    key_path=$1
  fi

  if [ ! -f "$key_path" ] || [ ! -s "$key_path" ]; then
    if [ "$key_is_staged" -eq 1 ]; then
      func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
    fi
    echo "Error: private key is missing or empty: $1" >&2
    return 1
  fi

  case "$4" in
    [0-9]*)
      # Reused and newly generated RSA keys must meet the same strength floor.
      # New keys stay private in a sibling stage until validation is complete.
      key_bits=$("$OPENSSL" rsa -in "$key_path" -noout -text 2>/dev/null |
        awk '/^Private-Key: \([0-9][0-9]* bit/ {
          value = $0
          sub(/^Private-Key: \(/, "", value)
          sub(/ bit.*$/, "", value)
          print value
          found = 1
          exit
        } END { if (!found) exit 1 }') || {
        if [ "$key_is_staged" -eq 1 ]; then
          func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
        fi
        echo "Error: cannot verify RSA private-key size: $1" >&2
        return 1
      }
      case "$key_bits" in
        ''|*[!0-9]*)
          if [ "$key_is_staged" -eq 1 ]; then
            func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
          fi
          echo "Error: invalid RSA private-key size reported for $1" >&2
          return 1
          ;;
      esac
      if [ "${#key_bits}" -lt 4 ] ||
         { [ "${#key_bits}" -eq 4 ] && [ "$key_bits" -lt 2048 ]; }; then
        if [ "$key_is_staged" -eq 1 ]; then
          func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
        fi
        echo "Error: private RSA key is below 2048 bits: $1 ($key_bits bits)" >&2
        return 1
      fi
      ;;
  esac

  if chmod 600 "$key_path"; then :; else
    key_status=$?
    if [ "$key_is_staged" -eq 1 ]; then
      func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
    fi
    echo "Error: cannot protect private key $1 (status=$key_status)" >&2
    return "$key_status"
  fi

  if [ "$key_is_staged" -eq 1 ]; then
    if func_validate_write_target "$1"; then :; else
      key_status=$?
      func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
      echo "Error: private-key destination became unsafe: $1" >&2
      return "$key_status"
    fi

    if [ "$key_target_identity" = "absent" ]; then
      if [ -e "$1" ] || [ -L "$1" ]; then
        func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
        echo "Error: private-key destination appeared while generating: $1" >&2
        return 1
      fi
      if mv -nT "$key_stage_file" "$1"; then :; else
        key_status=$?
        func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
        echo "Error: cannot atomically publish private key $1 (status=$key_status)" >&2
        return "$key_status"
      fi
      # GNU and BusyBox mv may return success for -n when another writer won.
      if [ -e "$key_stage_file" ] || [ -L "$key_stage_file" ]; then
        func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
        echo "Error: private-key destination appeared during publication: $1" >&2
        return 1
      fi
    else
      current_key_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' "$1") || {
        key_status=$?
        func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
        echo "Error: cannot recheck private-key destination $1 (status=$key_status)" >&2
        return "$key_status"
      }
      if [ "$current_key_identity" != "$key_target_identity" ]; then
        func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
        echo "Error: private-key destination changed while generating: $1" >&2
        return 1
      fi
      if mv -fT "$key_stage_file" "$1"; then :; else
        key_status=$?
        func_cleanup_certificate_stage "$key_stage_file" "$key_stage_dir" || :
        echo "Error: cannot atomically publish private key $1 (status=$key_status)" >&2
        return "$key_status"
      fi
    fi

    if func_cleanup_certificate_stage "" "$key_stage_dir"; then :; else
      key_status=$?
      echo "Error: private key was published but staging cleanup failed (status=$key_status)" >&2
      return "$key_status"
    fi
  fi
  if func_create_certificate_stage_dir "$2"; then
    request_stage_dir=$certificate_stage_dir
  else
    req_status=$?
    echo "Error: cannot create private certificate-request staging directory (status=$req_status)" >&2
    return "$req_status"
  fi
  request_stage_file="$request_stage_dir/certificate.pem"
  echo_process "Creating $2: $5"
  if "$OPENSSL" req -nodes $CA_TRUE -days "$3" -new -outform PEM -out "$request_stage_file" -key "$1" "$6" -subj "/CN=$5" &>/dev/null; then
    :
  else
    req_status=$?
    func_cleanup_certificate_stage "$request_stage_file" "$request_stage_dir" || :
    echo "Error: certificate request generation failed for $2 (status=$req_status)" >&2
    return "$req_status"
  fi
  if [ ! -s "$request_stage_file" ]; then
    func_cleanup_certificate_stage "$request_stage_file" "$request_stage_dir" || :
    echo "Error: certificate request generator produced no output: $2" >&2
    return 1
  fi
  if chmod "$target_mode" "$request_stage_file"; then :; else
    req_status=$?
    func_cleanup_certificate_stage "$request_stage_file" "$request_stage_dir" || :
    echo "Error: cannot preserve certificate request destination mode for $2 (status=$req_status)" >&2
    return "$req_status"
  fi
  if func_validate_write_target "$2"; then :; else
    req_status=$?
    func_cleanup_certificate_stage "$request_stage_file" "$request_stage_dir" || :
    echo "Error: certificate request destination became unsafe: $2" >&2
    return "$req_status"
  fi
  if [ "$target_identity" = "absent" ]; then
    if [ -e "$2" ] || [ -L "$2" ]; then
      func_cleanup_certificate_stage "$request_stage_file" "$request_stage_dir" || :
      echo "Error: certificate request destination appeared while generating: $2" >&2
      return 1
    fi
  else
    current_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' "$2") || {
      req_status=$?
      func_cleanup_certificate_stage "$request_stage_file" "$request_stage_dir" || :
      echo "Error: cannot recheck certificate request destination $2 (status=$req_status)" >&2
      return "$req_status"
    }
    if [ "$current_identity" != "$target_identity" ]; then
      func_cleanup_certificate_stage "$request_stage_file" "$request_stage_dir" || :
      echo "Error: certificate request destination changed while generating: $2" >&2
      return 1
    fi
  fi
  if mv -fT "$request_stage_file" "$2"; then :; else
    req_status=$?
    func_cleanup_certificate_stage "$request_stage_file" "$request_stage_dir" || :
    echo "Error: cannot atomically publish certificate request $2 (status=$req_status)" >&2
    return "$req_status"
  fi
  if func_cleanup_certificate_stage "" "$request_stage_dir"; then :; else
    req_status=$?
    echo "Error: certificate request was published but staging cleanup failed (status=$req_status)" >&2
    return "$req_status"
  fi
  echo_done
  return 0
}

# Allocate a private staging directory beside a certificate destination. The
# final rename is therefore atomic on the destination filesystem; exclusive
# mkdir avoids relying on the target BusyBox build's disabled mktemp applet.
func_create_certificate_stage_dir() {
  local target parent base saved_umask stage_pid attempts candidate stage_status

  certificate_stage_dir=
  target=$1
  case "$target" in
    */*)
      parent=${target%/*}
      base=${target##*/}
      [ -n "$parent" ] || parent=/
      ;;
    *)
      parent=.
      base=$target
      ;;
  esac
  case "$base" in ''|.|..) return 1 ;; esac

  saved_umask=$(umask) || return $?
  umask 077 || return $?
  IFS=' ' read -r stage_pid _ < /proc/self/stat || {
    stage_status=$?
    umask "$saved_umask" || :
    return "$stage_status"
  }

  attempts=0
  while [ "$attempts" -lt 32 ]; do
    if [ "$parent" = "/" ]; then
      candidate="/.${base}.cert.${stage_pid}.${attempts}"
    else
      candidate="${parent%/}/.${base}.cert.${stage_pid}.${attempts}"
    fi
    if mkdir "$candidate" 2>/dev/null; then
      if umask "$saved_umask"; then
        certificate_stage_dir=$candidate
        return 0
      else
        stage_status=$?
        rmdir "$candidate" 2>/dev/null || :
        return "$stage_status"
      fi
    else
      stage_status=$?
      if [ ! -e "$candidate" ] && [ ! -L "$candidate" ]; then
        umask "$saved_umask" || :
        return "$stage_status"
      fi
    fi
    attempts=$((attempts + 1))
  done

  umask "$saved_umask" || :
  return 1
}

func_cleanup_certificate_stage() {
  local file directory cleanup_status status

  file=$1
  directory=$2
  cleanup_status=0
  if [ -n "$file" ] && { [ -e "$file" ] || [ -L "$file" ]; }; then
    if rm -f "$file"; then :; else
      cleanup_status=$?
    fi
  fi
  if [ -n "$directory" ] && [ -d "$directory" ]; then
    if rmdir "$directory"; then :; else
      status=$?
      if [ "$cleanup_status" -eq 0 ]; then
        cleanup_status=$status
      fi
    fi
  fi
  if [ "$cleanup_status" -ne 0 ]; then
    echo "Error: cannot clean certificate staging directory $directory (status=$cleanup_status)" >&2
    return "$cleanup_status"
  fi
  return 0
}

sign_cert() {
  local sign_status cleanup_status target_mode target_identity current_identity
  local input_identity current_input_identity certificate_stage_file

  func_protect_private_key "$1" || return $?
  func_validate_existing_file "$2" input || return $?
  func_validate_existing_file "$3" input || return $?
  input_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' "$3") || {
    sign_status=$?
    echo "Error: cannot snapshot signing-request identity $3 (status=$sign_status)" >&2
    return "$sign_status"
  }
  func_validate_write_target "$4" || return $?
  # OpenSSL updates this persistent CA serial file while signing.
  func_validate_write_target ca.srl || return $?
  if [ ! -s "$1" ] || [ ! -s "$2" ]; then
    echo "Error: CA key or certificate not found" >&2
    return 1
  fi
  if [ ! -s "$3" ]; then
    echo "Error: certificate signing request not found: $3" >&2
    return 1
  fi

  # Snapshot the destination identity and mode. A concurrent replacement
  # must not be overwritten by a certificate generated against stale state.
  target_identity=absent
  target_mode=600
  if [ -e "$4" ] || [ -L "$4" ]; then
    target_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' "$4") || {
      sign_status=$?
      echo "Error: cannot snapshot certificate destination $4 (status=$sign_status)" >&2
      return "$sign_status"
    }
    target_mode=$(stat -c '%a' "$4") || {
      sign_status=$?
      echo "Error: cannot read certificate destination mode $4 (status=$sign_status)" >&2
      return "$sign_status"
    }
  fi

  if write_ext_cfs; then :; else
    sign_status=$?
    echo "Error: cannot prepare certificate extensions (status=$sign_status)" >&2
    return "$sign_status"
  fi
  if func_create_certificate_stage_dir "$4"; then :; else
    sign_status=$?
    echo "Error: cannot create private certificate staging directory (status=$sign_status)" >&2
    return "$sign_status"
  fi
  certificate_stage_file="$certificate_stage_dir/certificate.pem"

  echo_process "Signing $4"
  if "$OPENSSL" x509 -req -in "$3" -CA "$2" -CAkey "$1" -CAcreateserial -clrext -out "$certificate_stage_file" "$6" -extfile "$SSL_EXT_FILE" -days "$5" -extensions "$7" &>/dev/null; then
    :
  else
    sign_status=$?
    func_cleanup_certificate_stage "$certificate_stage_file" "$certificate_stage_dir" || :
    echo "Error: certificate signing failed for $4 (status=$sign_status)" >&2
    return "$sign_status"
  fi
  current_input_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' "$3") || {
    sign_status=$?
    func_cleanup_certificate_stage "$certificate_stage_file" "$certificate_stage_dir" || :
    echo "Error: cannot recheck signing-request identity after signing $3 (status=$sign_status)" >&2
    return "$sign_status"
  }
  if [ "$current_input_identity" != "$input_identity" ]; then
    func_cleanup_certificate_stage "$certificate_stage_file" "$certificate_stage_dir" || :
    echo "Error: signing request changed while OpenVPN was signing: $3" >&2
    return 1
  fi
  if [ ! -s "$certificate_stage_file" ]; then
    func_cleanup_certificate_stage "$certificate_stage_file" "$certificate_stage_dir" || :
    echo "Error: certificate signer produced no output for $4" >&2
    return 1
  fi
  if "$OPENSSL" x509 -in "$certificate_stage_file" -noout >/dev/null 2>&1; then :; else
    sign_status=$?
    func_cleanup_certificate_stage "$certificate_stage_file" "$certificate_stage_dir" || :
    echo "Error: certificate signer produced an invalid certificate for $4 (status=$sign_status)" >&2
    return "$sign_status"
  fi
  if chmod "$target_mode" "$certificate_stage_file"; then :; else
    sign_status=$?
    func_cleanup_certificate_stage "$certificate_stage_file" "$certificate_stage_dir" || :
    echo "Error: cannot preserve certificate destination mode for $4 (status=$sign_status)" >&2
    return "$sign_status"
  fi

  # Revalidate the leaf and reject any replacement made while OpenSSL ran.
  if func_validate_write_target "$4"; then :; else
    sign_status=$?
    func_cleanup_certificate_stage "$certificate_stage_file" "$certificate_stage_dir" || :
    echo "Error: certificate destination became unsafe while signing: $4" >&2
    return "$sign_status"
  fi
  if [ "$target_identity" = "absent" ]; then
    if [ -e "$4" ] || [ -L "$4" ]; then
      func_cleanup_certificate_stage "$certificate_stage_file" "$certificate_stage_dir" || :
      echo "Error: certificate destination appeared while signing: $4" >&2
      return 1
    fi
  else
    current_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' "$4") || {
      sign_status=$?
      func_cleanup_certificate_stage "$certificate_stage_file" "$certificate_stage_dir" || :
      echo "Error: cannot recheck certificate destination $4 (status=$sign_status)" >&2
      return "$sign_status"
    }
    if [ "$current_identity" != "$target_identity" ]; then
      func_cleanup_certificate_stage "$certificate_stage_file" "$certificate_stage_dir" || :
      echo "Error: certificate destination changed while signing: $4" >&2
      return 1
    fi
  fi

  if mv -fT "$certificate_stage_file" "$4"; then :; else
    sign_status=$?
    func_cleanup_certificate_stage "$certificate_stage_file" "$certificate_stage_dir" || :
    echo "Error: cannot atomically publish certificate $4 (status=$sign_status)" >&2
    return "$sign_status"
  fi
  if func_cleanup_certificate_stage "" "$certificate_stage_dir"; then :; else
    cleanup_status=$?
    echo "Error: certificate was published but staging cleanup failed (status=$cleanup_status)" >&2
    return "$cleanup_status"
  fi

  current_input_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' "$3") || {
    cleanup_status=$?
    echo "Error: certificate was published but signing-request identity could not be rechecked (status=$cleanup_status): $3" >&2
    return "$cleanup_status"
  }
  if [ "$current_input_identity" != "$input_identity" ]; then
    echo "Error: certificate was published but signing request changed before cleanup; preserving $3" >&2
    return 1
  fi
  if rm -f "$3"; then :; else
    cleanup_status=$?
    echo "Error: certificate generated but signing-request cleanup failed (status=$cleanup_status)" >&2
    return "$cleanup_status"
  fi
  echo_done
  return 0
}

# Create a private staging directory using exclusive mkdir.
func_create_dh_stage_dir() {
  local saved_umask stage_pid attempts candidate stage_status

  dh_stage_dir=
  saved_umask=$(umask) || return $?
  umask 077 || return $?
  IFS=' ' read -r stage_pid _ < /proc/self/stat || {
    stage_status=$?
    umask "$saved_umask" || :
    return "$stage_status"
  }
  attempts=0
  while [ "$attempts" -lt 32 ]; do
    candidate="./.dh1024.pem.${stage_pid}.${attempts}"
    if mkdir "$candidate" 2>/dev/null; then
      umask "$saved_umask"
      stage_status=$?
      if [ "$stage_status" -ne 0 ]; then
        rmdir "$candidate" 2>/dev/null || :
        return "$stage_status"
      fi
      dh_stage_dir=$candidate
      return 0
    else
      stage_status=$?
      if [ ! -e "$candidate" ] && [ ! -L "$candidate" ]; then
        umask "$saved_umask" || :
        return "$stage_status"
      fi
    fi
    attempts=$((attempts + 1))
  done
  umask "$saved_umask" || :
  return 1
}

func_cleanup_dh_stage() {
  local cleanup_status=0 stage_status

  if [ -n "$dh_tmp" ]; then
    if rm -f "$dh_tmp"; then
      :
    else
      cleanup_status=$?
    fi
  fi
  if [ -n "$dh_tmp_dir" ]; then
    if rmdir "$dh_tmp_dir"; then
      :
    else
      stage_status=$?
      if [ "$cleanup_status" -eq 0 ]; then
        cleanup_status=$stage_status
      fi
    fi
  fi
  if [ "$cleanup_status" -ne 0 ]; then
    echo "Error: cannot clean private DH staging directory (status=$cleanup_status): $dh_tmp_dir" >&2
    return "$cleanup_status"
  fi
  dh_tmp=
  dh_tmp_dir=
  return 0
}

make_dh() {
  local dh_status dh_tmp dh_tmp_dir dh_stage_dir dh_bits dh_target_identity dh_current_identity

  func_validate_write_target "dh1024.pem" || return $?
  dh_target_identity=absent
  if [ -e dh1024.pem ] || [ -L dh1024.pem ]; then
    dh_target_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' dh1024.pem) || {
      dh_status=$?
      echo "Error: cannot snapshot existing DH parameters (status=$dh_status)" >&2
      return "$dh_status"
    }
  fi
  if [ -s dh1024.pem ]; then
    dh_bits=$("$OPENSSL" dhparam -in dh1024.pem -text -noout 2>/dev/null |
      awk '/DH Parameters: \([0-9][0-9]* bit/ {
        value = $0
        sub(/^.*DH Parameters: \(/, "", value)
        sub(/ bit.*$/, "", value)
        print value
        found = 1
        exit
      } END { if (!found) exit 1 }') || {
      echo "Error: cannot verify existing DH parameters in dh1024.pem" >&2
      return 1
    }
    case "$dh_bits" in
      ''|*[!0-9]*)
        echo "Error: invalid DH parameter size reported for dh1024.pem" >&2
        return 1
        ;;
    esac
    if [ "${#dh_bits}" -ge 4 ] &&
       { [ "${#dh_bits}" -gt 4 ] || [ "$dh_bits" -ge "$DH_BITS" ]; }; then
      echo_process "Skipping DH Parameters ($dh_bits bits)"
      echo_done
      return 0
    fi
    echo_process "Replacing weak DH Parameters ($dh_bits bits)"
  else
    echo_process "Creating DH Parameters (may take long time, be patient)"
  fi

  # Keep an existing file until new parameters are complete and verified.
  # The dh1024.pem name is retained for compatibility with old configs.
  if func_create_dh_stage_dir; then
    dh_tmp_dir=$dh_stage_dir
  else
    dh_status=$?
    echo "Error: cannot create private DH staging directory (status=$dh_status)" >&2
    return "$dh_status"
  fi
  dh_tmp="$dh_tmp_dir/dh1024.pem"
  if "$OPENSSL" dhparam -out "$dh_tmp" "$DH_BITS" &>/dev/null; then :
  else
    dh_status=$?
    func_cleanup_dh_stage || :
    echo "Error: DH parameter generation failed (status=$dh_status)" >&2
    return "$dh_status"
  fi
  if [ ! -s "$dh_tmp" ]; then
    func_cleanup_dh_stage || :
    echo "Error: DH parameter generator produced no output" >&2
    return 1
  fi
  dh_bits=$("$OPENSSL" dhparam -in "$dh_tmp" -text -noout 2>/dev/null |
    awk '/DH Parameters: \([0-9][0-9]* bit/ {
      value = $0
      sub(/^.*DH Parameters: \(/, "", value)
      sub(/ bit.*$/, "", value)
      print value
      found = 1
      exit
    } END { if (!found) exit 1 }') || {
    func_cleanup_dh_stage || :
    echo "Error: cannot verify generated DH parameters" >&2
    return 1
  }
  case "$dh_bits" in
    ''|*[!0-9]*)
      func_cleanup_dh_stage || :
      echo "Error: invalid generated DH parameter size" >&2
      return 1
      ;;
  esac
  if [ "${#dh_bits}" -lt 4 ] ||
     { [ "${#dh_bits}" -eq 4 ] && [ "$dh_bits" -lt "$DH_BITS" ]; }; then
    func_cleanup_dh_stage || :
    echo "Error: generated DH parameters are below $DH_BITS bits ($dh_bits bits)" >&2
    return 1
  fi
  if chmod 600 "$dh_tmp"; then :
  else
    dh_status=$?
    func_cleanup_dh_stage || :
    echo "Error: cannot protect temporary DH parameters (status=$dh_status)" >&2
    return "$dh_status"
  fi
  if func_validate_write_target "dh1024.pem"; then :; else
    dh_status=$?
    func_cleanup_dh_stage || :
    echo "Error: DH parameter destination became unsafe during generation (status=$dh_status)" >&2
    return "$dh_status"
  fi
  if [ "$dh_target_identity" = "absent" ]; then
    if [ -e dh1024.pem ] || [ -L dh1024.pem ]; then
      func_cleanup_dh_stage || :
      echo "Error: DH parameter destination appeared during generation" >&2
      return 1
    fi
    if mv -nT "$dh_tmp" dh1024.pem; then :
    else
      dh_status=$?
      func_cleanup_dh_stage || :
      echo "Error: cannot publish DH parameters (status=$dh_status)" >&2
      return "$dh_status"
    fi
    if [ -e "$dh_tmp" ] || [ -L "$dh_tmp" ]; then
      func_cleanup_dh_stage || :
      echo "Error: DH parameter destination appeared during atomic publication" >&2
      return 1
    fi
  else
    dh_current_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' dh1024.pem) || {
      dh_status=$?
      func_cleanup_dh_stage || :
      echo "Error: cannot recheck existing DH parameters (status=$dh_status)" >&2
      return "$dh_status"
    }
    if [ "$dh_current_identity" != "$dh_target_identity" ]; then
      func_cleanup_dh_stage || :
      echo "Error: DH parameter destination changed during generation" >&2
      return 1
    fi
    if mv -fT "$dh_tmp" dh1024.pem; then :
    else
      dh_status=$?
      func_cleanup_dh_stage || :
      echo "Error: cannot publish DH parameters (status=$dh_status)" >&2
      return "$dh_status"
    fi
  fi
  if func_cleanup_dh_stage; then :
  else
    dh_status=$?
    echo "Error: DH parameters were published but staging cleanup failed (status=$dh_status)" >&2
    return "$dh_status"
  fi
  echo_done
  return 0
}
# Generate one OpenVPN static secret into a private sibling directory and
# publish it only after the complete output has been protected.
func_generate_openvpn_secret() {
  local destination key_type label secret_status target_identity current_identity
  local secret_stage_dir secret_stage_file

  destination=$1
  key_type=$2
  label=$3
  func_validate_write_target "$destination" || return $?
  target_identity=absent
  if [ -e "$destination" ] || [ -L "$destination" ]; then
    target_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' "$destination") || {
      secret_status=$?
      echo "Error: cannot snapshot $label destination (status=$secret_status): $destination" >&2
      return "$secret_status"
    }
  fi

  if func_create_certificate_stage_dir "$destination"; then
    secret_stage_dir=$certificate_stage_dir
  else
    secret_status=$?
    echo "Error: cannot create private $label staging directory (status=$secret_status)" >&2
    return "$secret_status"
  fi
  secret_stage_file="$secret_stage_dir/secret"

  if "$OPENVPN" --genkey "$key_type" "$secret_stage_file" &>/dev/null; then
    :
  else
    secret_status=$?
    func_cleanup_certificate_stage "$secret_stage_file" "$secret_stage_dir" || :
    echo "Error: $label generation failed (status=$secret_status)" >&2
    return "$secret_status"
  fi
  if [ ! -s "$secret_stage_file" ]; then
    func_cleanup_certificate_stage "$secret_stage_file" "$secret_stage_dir" || :
    echo "Error: $label generator produced no key" >&2
    return 1
  fi
  if chmod 600 "$secret_stage_file"; then
    :
  else
    secret_status=$?
    func_cleanup_certificate_stage "$secret_stage_file" "$secret_stage_dir" || :
    echo "Error: cannot protect staged $label (status=$secret_status)" >&2
    return "$secret_status"
  fi

  if func_validate_write_target "$destination"; then
    :
  else
    secret_status=$?
    func_cleanup_certificate_stage "$secret_stage_file" "$secret_stage_dir" || :
    echo "Error: $label destination became unsafe during generation (status=$secret_status)" >&2
    return "$secret_status"
  fi

  if [ "$target_identity" = "absent" ]; then
    if [ -e "$destination" ] || [ -L "$destination" ]; then
      func_cleanup_certificate_stage "$secret_stage_file" "$secret_stage_dir" || :
      echo "Error: $label destination appeared during generation: $destination" >&2
      return 1
    fi
    if mv -nT "$secret_stage_file" "$destination"; then
      :
    else
      secret_status=$?
      func_cleanup_certificate_stage "$secret_stage_file" "$secret_stage_dir" || :
      echo "Error: cannot publish $label (status=$secret_status)" >&2
      return "$secret_status"
    fi
    if [ -e "$secret_stage_file" ] || [ -L "$secret_stage_file" ]; then
      func_cleanup_certificate_stage "$secret_stage_file" "$secret_stage_dir" || :
      echo "Error: $label destination appeared during atomic publication" >&2
      return 1
    fi
  else
    current_identity=$(stat -c '%d:%i:%h:%u:%a:%s:%y:%z' "$destination") || {
      secret_status=$?
      func_cleanup_certificate_stage "$secret_stage_file" "$secret_stage_dir" || :
      echo "Error: cannot recheck $label destination (status=$secret_status)" >&2
      return "$secret_status"
    }
    if [ "$current_identity" != "$target_identity" ]; then
      func_cleanup_certificate_stage "$secret_stage_file" "$secret_stage_dir" || :
      echo "Error: $label destination changed during generation: $destination" >&2
      return 1
    fi
    if mv -fT "$secret_stage_file" "$destination"; then
      :
    else
      secret_status=$?
      func_cleanup_certificate_stage "$secret_stage_file" "$secret_stage_dir" || :
      echo "Error: cannot publish $label (status=$secret_status)" >&2
      return "$secret_status"
    fi
  fi

  if func_cleanup_certificate_stage "" "$secret_stage_dir"; then
    :
  else
    secret_status=$?
    echo "Error: $label was published but staging cleanup failed (status=$secret_status)" >&2
    return "$secret_status"
  fi
  return 0
}

make_ta_tc2() {
  #
  # $1 --> ta key name
  #
  # $2 --> server tc2 key name
  #
  func_validate_write_target "$1" || return $?
  func_validate_write_target "$2" || return $?
  if [ ! -x "$OPENVPN" ] ; then
    echo_process "Skipping TLS Auth/Crypt key. $OPENVPN not found."
    echo_done
    return 1
  fi

  if [ -s "$1" ] ; then
    echo_process "Skipping TLS Auth key. File exists"
    if chmod 600 "$1"; then :; else
      key_status=$?
      echo "Error: cannot protect TLS Auth key (status=$key_status)" >&2
      return "$key_status"
    fi
  else
    echo_process "Creating TLS Auth key"
    func_generate_openvpn_secret "$1" secret "TLS Auth key" || return $?
  fi
  echo_done

  if [ -s "$2" ] ; then
    echo_process "Skipping TLS Crypt v2 server key. File exists"
    if chmod 600 "$2"; then :; else
      key_status=$?
      echo "Error: cannot protect TLS Crypt v2 server key (status=$key_status)" >&2
      return "$key_status"
    fi
  else
    echo_process "Creating TLS Crypt v2 server key"
    func_generate_openvpn_secret "$2" tls-crypt-v2-server "TLS Crypt v2 server key" || return $?
  fi
  echo_done
}

server() {
  local CRT_PATH_X=$CRT_PATH_SRV
  if ! func_ensure_trusted_directory_path "$CRT_PATH_X"; then
    echo "Error: refusing untrusted server certificate directory: $CRT_PATH_X" >&2
    return 1
  fi
  if ! cd "$CRT_PATH_X"; then echo "Error: can't cd to $CRT_PATH_X" >&2; return 1; fi
  make_cert "$CA_KEY" "$CA_CRT" "$CA_DAYS" "$RSA_BITS" "$CA_CN" "$DGST_ALG" ca || return $?
  [ -z "$CN" ] && CN="OpenVPN Server"
  make_cert "$SERVER_KEY" server.csr "$CERT_DAYS" "$RSA_BITS" "$CN" "$DGST_ALG" || return $?
  sign_cert "$CA_KEY" "$CA_CRT" server.csr "$SERVER_CRT" "$CERT_DAYS" "$DGST_ALG" server || return $?
  make_dh "$DH_BITS" || return $?
  make_ta_tc2 "$TA_KEY" "$STC2_KEY"
}

client_csr() {
  local CRT_PATH_X=$CRT_PATH_CLI
  if ! func_ensure_trusted_directory_path "$CRT_PATH_X"; then
    echo "Error: refusing untrusted client certificate directory: $CRT_PATH_X" >&2
    return 1
  fi
  if ! cd "$CRT_PATH_X"; then echo "Error: can't cd to $CRT_PATH_X" >&2; return 1; fi
  [ -z "$CN" ] && func_help
  make_cert "$CLIENT_KEY" client.csr "$CERT_DAYS" "$RSA_BITS" "$CN" "$DGST_ALG"
}

client_sign() {
  [ -z "$CSR_PATH" ] && func_help
  if [ "${CSR_PATH:0:1}" != "/" ]; then CSR_PATH=`pwd`/"$CSR_PATH"; fi
  local CRT_PATH_X=$CRT_PATH_SRV
  func_validate_existing_file "$CSR_PATH" input || return $?
  if ! func_ensure_trusted_directory_path "$CRT_PATH_X"; then
    echo "Error: refusing untrusted server certificate directory: $CRT_PATH_X" >&2
    return 1
  fi
  if ! cd "$CRT_PATH_X"; then echo "Error: can't cd to $CRT_PATH_X" >&2; return 1; fi
  if [ ! -f "$CSR_PATH" ]; then echo "Error: $CSR_PATH - file not found" >&2; return 1; fi
  sign_cert "$CA_KEY" "$CA_CRT" "$CSR_PATH" "${CSR_PATH%.*}.crt" "$CERT_DAYS" "$DGST_ALG" client
}

client() {
  client_csr || return $?
  CSR_PATH="$CRT_PATH_CLI/client.csr"
  client_sign
}

ssl_view () {
  [ -z "$CSR_PATH" ] && func_help
case ${CSR_PATH##*.} in
	crt) "$OPENSSL" x509 -in "$CSR_PATH" -noout -text ;;
	csr) "$OPENSSL" req -in "$CSR_PATH" -noout -text ;;
	*)   func_help ;;
esac
}

if [ "$ACTION" = "ssl_view" ]; then
  eval "$ACTION"
else
  func_run_cert_action_locked
fi
