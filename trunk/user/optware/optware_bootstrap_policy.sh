#!/bin/sh
# Harden the upstream Entware installer before executing it as root.

# Use bounded exclusive mkdir staging: firmware BusyBox omits CONFIG_MKTEMP.
optware_bootstrap_create_stage_dir()
{
    [ "$#" -eq 1 ] || return 2
    ob_stage_prefix=$1
    case "$ob_stage_prefix" in /*) ;; *) return 1 ;; esac
    [ "${ob_stage_prefix##*/}" = "entware-bootstrap" ] || return 1
    ob_stage_parent=${ob_stage_prefix%/*}
    if [ "$ob_stage_parent" != "/tmp" ] || [ -L "$ob_stage_parent" ] || [ ! -d "$ob_stage_parent" ]; then return 1; fi
    ob_stage_attempt=0
    while [ "$ob_stage_attempt" -lt 16 ]; do
        ob_stage_candidate="${ob_stage_prefix}.stage.$$.$ob_stage_attempt"
        if (umask 077; mkdir "$ob_stage_candidate") 2>/dev/null; then
            if [ -L "$ob_stage_candidate" ] || [ ! -d "$ob_stage_candidate" ]; then return 1; fi
            printf '%s\n' "$ob_stage_candidate"
            return 0
        fi
        ob_stage_attempt=$((ob_stage_attempt + 1))
    done
    return 1
}

optware_bootstrap_cleanup_stage_dir()
{
    [ "$#" -eq 1 ] || return 2
    ob_cleanup_dir=$1
    ob_cleanup_parent=${ob_cleanup_dir%/*}
    ob_cleanup_name=${ob_cleanup_dir##*/}
    case "$ob_cleanup_name" in entware-bootstrap.stage.*) ;; *) return 1 ;; esac
    if [ "$ob_cleanup_parent" != "/tmp" ] || [ -L "$ob_cleanup_parent" ] ||
       [ ! -d "$ob_cleanup_parent" ] || [ -L "$ob_cleanup_dir" ]; then return 1; fi
    if [ ! -e "$ob_cleanup_dir" ]; then return 0; fi
    [ -d "$ob_cleanup_dir" ] || return 1
    rm -rf "$ob_cleanup_dir"
}


optware_bootstrap_patch_installer()
{
    [ "$#" -eq 2 ] || return 2
    obp_source=$1
    obp_destination=$2
    [ -f "$obp_source" ] && [ ! -L "$obp_source" ] && [ -r "$obp_source" ] || return 1
    [ -n "$obp_destination" ] && [ ! -e "$obp_destination" ] && [ ! -L "$obp_destination" ] || return 1

    if ! awk '
        NR == 1 {
            if ($0 != "#!/bin/sh") invalid = 1
            print
            print "set -e"
            next
        }
        {
            line = $0
            gsub(/http:\/\/bin[.]entware[.]net\//, "https://bin.entware.net/", line)
            if (index(line, "http://") != 0) insecure_url = 1
            if (line ~ /^[[:space:]]*URL[[:space:]]*=[[:space:]]*https:\/\/bin[.]entware[.]net\/.*$/) url_count++
            if (line ~ /^[[:space:]]*wget[[:space:]]/) {
                download_count++
                is_config_download = (line ~ /^[[:space:]]*wget[[:space:]]+\$URL\/opkg[.]conf[[:space:]]+-O[[:space:]]+\/opt\/etc\/opkg[.]conf[[:space:]]*$/)
                sub(/wget[[:space:]]+/, "wget -T 60 ", line)
                print line
                if (is_config_download) {
                    config_download_count++
                    print "if ! sed -i \"s|http://bin.entware.net/|https://bin.entware.net/|g\" /opt/etc/opkg.conf; then"
                    print "    exit 1"
                    print "fi"
                    print "if grep -q \"http://\" /opt/etc/opkg.conf; then"
                    print "    exit 1"
                    print "fi"
                }
                next
            }
            print line
        }
        END {
            if (NR == 0 || invalid || url_count != 1 || download_count != 2 ||
                config_download_count != 1 || insecure_url) exit 1
        }
    ' "$obp_source" > "$obp_destination"; then
        rm -f "$obp_destination"
        return 1
    fi

    if [ -L "$obp_destination" ] || [ ! -f "$obp_destination" ] ||
       [ ! -s "$obp_destination" ] || ! sh -n "$obp_destination"; then
        rm -f "$obp_destination"
        return 1
    fi
    return 0
}

# Validate every configured Entware feed before treating an installation as
# complete. Keep local file feeds for offline deployments; all remote feeds
# must use HTTPS, and malformed/unknown source directives fail closed.
optware_bootstrap_config_is_secure()
{
    [ "$#" -eq 1 ] || return 2
    obc_config=$1
    [ -f "$obc_config" ] && [ ! -L "$obc_config" ] &&
        [ -s "$obc_config" ] && [ -r "$obc_config" ] || return 1

    awk '
        /^[[:space:]]*#/ || /^[[:space:]]*$/ { next }
        $1 ~ /^src(\/|$)/ {
            source_count++
            url = $3
            local_file_url = (substr(url, 1, 6) == "file:/" &&
                              length(url) > 6 &&
                              (substr(url, 1, 7) != "file://" ||
                               substr(url, 1, 8) == "file:///"))
            https_host_start = substr(url, 9, 1)
            secure_url = ((substr(url, 1, 8) == "https://" &&
                           length(url) > 8 &&
                           (https_host_start ~ /[A-Za-z0-9]/ ||
                            https_host_start == "[")) ||
                          local_file_url)
            if (($1 != "src" && $1 != "src/gz") || NF != 3 || !secure_url)
                invalid = 1
        }
        END {
            if (source_count == 0 || invalid)
                exit 1
        }
    ' "$obc_config"
}
