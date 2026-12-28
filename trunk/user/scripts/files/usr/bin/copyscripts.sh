#!/bin/sh
# Validate a single directory component before any privileged writer uses it.
# The caller must validate each parent component from the trusted root down.
ensure_trusted_child_directory() {
	copyscripts_child_path=$1
	copyscripts_child_parent=${copyscripts_child_path%/*}
	if [ "$copyscripts_child_parent" = "$copyscripts_child_path" ]; then
		copyscripts_child_parent=.
	fi

	if [ -L "$copyscripts_child_parent" ] || [ ! -d "$copyscripts_child_parent" ]; then
		logger -t "启动脚本" "拒绝不可信目录父路径：$copyscripts_child_parent"
		return 1
	fi
	if [ -L "$copyscripts_child_path" ]; then
		logger -t "启动脚本" "拒绝符号链接目录：$copyscripts_child_path"
		return 1
	fi
	if [ -e "$copyscripts_child_path" ]; then
		if [ ! -d "$copyscripts_child_path" ]; then
			logger -t "启动脚本" "拒绝非目录路径：$copyscripts_child_path"
			return 1
		fi
		return 0
	fi

	# PID 1 calls this script with umask 0000; do not inherit that permissive mask.
	if ! (umask 022; mkdir "$copyscripts_child_path"); then
		# A concurrently-created real directory is acceptable; links and
		# non-directories are not. mkdir itself never follows an existing link.
		if [ -L "$copyscripts_child_path" ] || [ ! -d "$copyscripts_child_path" ]; then
			logger -t "启动脚本" "目录创建失败或路径发生变化：$copyscripts_child_path"
			return 1
		fi
	fi
	if [ -L "$copyscripts_child_path" ] || [ ! -d "$copyscripts_child_path" ]; then
		logger -t "启动脚本" "拒绝目录创建后的路径变化：$copyscripts_child_path"
		return 1
	fi
	return 0
}

cleanup_ca_trust_stage() {
	copyscripts_ca_cleanup_stage=$1
	if [ -z "$copyscripts_ca_cleanup_stage" ]; then
		return 0
	fi
	if [ -L "$copyscripts_ca_cleanup_stage" ] || [ ! -d "$copyscripts_ca_cleanup_stage" ]; then
		logger -t "启动脚本" "CA 证书暂存目录发生变化：$copyscripts_ca_cleanup_stage"
		return 1
	fi
	if ! rm -rf "$copyscripts_ca_cleanup_stage"; then
		logger -t "启动脚本" "CA 证书暂存目录清理失败：$copyscripts_ca_cleanup_stage"
		return 1
	fi
	return 0
}

# Roll back every CA leaf changed by an interrupted publication.
rollback_ca_trust_stage() {
	copyscripts_ca_rollback_stage_certs=$1
	copyscripts_ca_rollback_live_dir=$2
	copyscripts_ca_rollback_backup_dir=$3
	copyscripts_ca_rollback_journal_dir=$4
	copyscripts_ca_rollback_restored_dir=$5
	copyscripts_ca_rollback_status=0

	if [ -L "$copyscripts_ca_rollback_restored_dir" ] ||
	   [ ! -d "$copyscripts_ca_rollback_restored_dir" ]; then
		logger -t "启动脚本" "CA 回滚恢复标记目录不可信：$copyscripts_ca_rollback_restored_dir"
		return 1
	fi

	for copyscripts_ca_rollback_marker in "$copyscripts_ca_rollback_journal_dir"/* "$copyscripts_ca_rollback_journal_dir"/.[!.]* "$copyscripts_ca_rollback_journal_dir"/..?*; do
		[ -e "$copyscripts_ca_rollback_marker" ] || [ -L "$copyscripts_ca_rollback_marker" ] || continue
		copyscripts_ca_rollback_name=${copyscripts_ca_rollback_marker##*/}
		copyscripts_ca_rollback_staged="$copyscripts_ca_rollback_stage_certs/$copyscripts_ca_rollback_name"
		copyscripts_ca_rollback_backup="$copyscripts_ca_rollback_backup_dir/$copyscripts_ca_rollback_name"
		copyscripts_ca_rollback_destination="$copyscripts_ca_rollback_live_dir/$copyscripts_ca_rollback_name"
		copyscripts_ca_rollback_restored="$copyscripts_ca_rollback_restored_dir/$copyscripts_ca_rollback_name"

		if [ -e "$copyscripts_ca_rollback_backup" ] || [ -L "$copyscripts_ca_rollback_backup" ]; then
			# Mark the original leaf before moving its backup back. If a later
			# retry sees no backup and no staged leaf, this marker distinguishes
			# an already-restored original from a newly-published leaf to remove.
			if [ -L "$copyscripts_ca_rollback_restored" ] ||
			   { [ -e "$copyscripts_ca_rollback_restored" ] &&
			     [ ! -f "$copyscripts_ca_rollback_restored" ]; }; then
				logger -t "启动脚本" "CA 回滚恢复标记无效：$copyscripts_ca_rollback_name"
				copyscripts_ca_rollback_status=1
				continue
			fi
			if [ ! -f "$copyscripts_ca_rollback_restored" ] &&
			   ! (umask 077; : > "$copyscripts_ca_rollback_restored"); then
				logger -t "启动脚本" "无法记录已恢复的原 CA 条目：$copyscripts_ca_rollback_name"
				copyscripts_ca_rollback_status=1
				continue
			fi
			if [ -e "$copyscripts_ca_rollback_destination" ] || [ -L "$copyscripts_ca_rollback_destination" ]; then
				if ! rm -f "$copyscripts_ca_rollback_destination"; then
					logger -t "启动脚本" "无法移除失败发布的 CA 条目：$copyscripts_ca_rollback_destination"
					copyscripts_ca_rollback_status=1
					continue
				fi
			fi
			if ! mv -fT "$copyscripts_ca_rollback_backup" "$copyscripts_ca_rollback_destination"; then
				logger -t "启动脚本" "无法恢复原 CA 条目：$copyscripts_ca_rollback_destination"
				copyscripts_ca_rollback_status=1
			fi
		elif [ -e "$copyscripts_ca_rollback_restored" ] ||
		     [ -L "$copyscripts_ca_rollback_restored" ]; then
			if [ -L "$copyscripts_ca_rollback_restored" ] ||
			   [ ! -f "$copyscripts_ca_rollback_restored" ] ||
			   { [ ! -e "$copyscripts_ca_rollback_destination" ] &&
			     [ ! -L "$copyscripts_ca_rollback_destination" ]; }; then
				logger -t "启动脚本" "已标记恢复的原 CA 条目缺失：$copyscripts_ca_rollback_name"
				copyscripts_ca_rollback_status=1
			fi
		elif [ ! -e "$copyscripts_ca_rollback_staged" ] && [ ! -L "$copyscripts_ca_rollback_staged" ]; then
			# No backup or restore marker plus a consumed staged leaf means new data.
			if [ -e "$copyscripts_ca_rollback_destination" ] || [ -L "$copyscripts_ca_rollback_destination" ]; then
				if ! rm -f "$copyscripts_ca_rollback_destination"; then
					logger -t "启动脚本" "无法移除新增的 CA 条目：$copyscripts_ca_rollback_destination"
					copyscripts_ca_rollback_status=1
				fi
			fi
		fi
	done

	return "$copyscripts_ca_rollback_status"
}

install_ca_trust_store() {
	copyscripts_cert_archive="${COPYSCRIPTS_CERT_ARCHIVE:-/etc_ro/certs.tgz}"
	copyscripts_cert_dir="${COPYSCRIPTS_CERT_DIR:-/etc/ssl}"
	copyscripts_ca_certs_dir="$copyscripts_cert_dir/certs"
	copyscripts_ca_bundle="$copyscripts_ca_certs_dir/ca-certificates.crt"

	if ! ensure_trusted_child_directory "$copyscripts_cert_dir"; then
		logger -t "启动脚本" "CA 证书目录不可信：$copyscripts_cert_dir"
		return 1
	fi
	if ! ensure_trusted_child_directory "$copyscripts_ca_certs_dir"; then
		logger -t "启动脚本" "CA 证书子目录不可信：$copyscripts_ca_certs_dir"
		return 1
	fi

	# Archive-controlled directory modes must never replace the live trust
	# store. Only the validated CA bundle leaf is published from private stage.
	copyscripts_ca_uid=$(id -u) || return 1
	for copyscripts_ca_checked_dir in "$copyscripts_cert_dir" "$copyscripts_ca_certs_dir"; do
		copyscripts_ca_dir_info=$(stat -c '%u %a' "$copyscripts_ca_checked_dir") || {
			logger -t "启动脚本" "无法验证 CA 目录元数据：$copyscripts_ca_checked_dir"
			return 1
		}
		set -- $copyscripts_ca_dir_info
		if [ "$#" -ne 2 ] || [ "$1" != "$copyscripts_ca_uid" ]; then
			logger -t "启动脚本" "CA 目录所有者不可信：$copyscripts_ca_checked_dir"
			return 1
		fi
		copyscripts_ca_dir_mode=$((0$2))
		if [ $((copyscripts_ca_dir_mode & 0022)) -ne 0 ]; then
			logger -t "启动脚本" "CA 目录可被组或其他用户写入：$copyscripts_ca_checked_dir"
			return 1
		fi
	done
	if [ -L "$copyscripts_ca_bundle" ]; then
		logger -t "启动脚本" "拒绝覆盖符号链接 CA 证书包：$copyscripts_ca_bundle"
		return 1
	fi
	if [ -e "$copyscripts_ca_bundle" ]; then
		if [ ! -f "$copyscripts_ca_bundle" ]; then
			logger -t "启动脚本" "拒绝覆盖非普通文件 CA 证书包：$copyscripts_ca_bundle"
			return 1
		fi
		copyscripts_ca_bundle_info=$(stat -c '%u %a %h' "$copyscripts_ca_bundle") || {
			logger -t "启动脚本" "无法验证现有 CA 证书包元数据：$copyscripts_ca_bundle"
			return 1
		}
		set -- $copyscripts_ca_bundle_info
		if [ "$#" -ne 3 ] || [ "$1" != "$copyscripts_ca_uid" ] || [ "$3" != 1 ]; then
			logger -t "启动脚本" "现有 CA 证书包所有者或链接数不可信：$copyscripts_ca_bundle"
			return 1
		fi
		copyscripts_ca_bundle_mode=$((0$2))
		if [ $((copyscripts_ca_bundle_mode & 0022)) -ne 0 ]; then
			logger -t "启动脚本" "现有 CA 证书包可被组或其他用户写入：$copyscripts_ca_bundle"
			return 1
		fi
	fi

	# Extract into a private sibling directory. Rejected archive entries and
	# unsafe metadata never touch the live CA bundle or its parent directory.
	copyscripts_ca_stage_attempt=0
	copyscripts_ca_stage_dir=
	while [ "$copyscripts_ca_stage_attempt" -lt 16 ]; do
		copyscripts_ca_candidate="$copyscripts_cert_dir/.ca-trust-stage.$$.$copyscripts_ca_stage_attempt"
		if (umask 077; mkdir "$copyscripts_ca_candidate") 2>/dev/null; then
			copyscripts_ca_stage_dir=$copyscripts_ca_candidate
			break
		fi
		copyscripts_ca_stage_attempt=$((copyscripts_ca_stage_attempt + 1))
	done
	if [ -z "$copyscripts_ca_stage_dir" ]; then
		logger -t "启动脚本" "无法分配私有 CA 证书暂存目录"
		return 1
	fi

	copyscripts_ca_stage_contents="$copyscripts_ca_stage_dir/contents"
	copyscripts_ca_stage_certs="$copyscripts_ca_stage_contents/certs"
	copyscripts_ca_stage_bundle="$copyscripts_ca_stage_certs/ca-certificates.crt"
	copyscripts_ca_backup_dir="$copyscripts_ca_stage_dir/backup"
	copyscripts_ca_journal_dir="$copyscripts_ca_stage_dir/journal"
	copyscripts_ca_restored_dir="$copyscripts_ca_stage_dir/restored"
	copyscripts_ca_install_status=0
	copyscripts_ca_rollback_required=0
	copyscripts_ca_rollback_failed=0

	if ! (umask 077; mkdir "$copyscripts_ca_stage_contents"); then
		logger -t "启动脚本" "无法创建私有 CA 归档暂存目录"
		copyscripts_ca_install_status=1
	elif ! tar -xzpf "$copyscripts_cert_archive" -C "$copyscripts_ca_stage_contents"; then
		logger -t "启动脚本" "CA 证书归档解压失败：$copyscripts_cert_archive"
		copyscripts_ca_install_status=1
	elif [ -L "$copyscripts_ca_stage_certs" ] || [ ! -d "$copyscripts_ca_stage_certs" ]; then
		logger -t "启动脚本" "CA 归档中的 certs 路径不是普通目录"
		copyscripts_ca_install_status=1
	elif [ -L "$copyscripts_ca_stage_bundle" ] || [ ! -f "$copyscripts_ca_stage_bundle" ] || [ ! -s "$copyscripts_ca_stage_bundle" ] || [ ! -r "$copyscripts_ca_stage_bundle" ]; then
		logger -t "启动脚本" "CA 归档中的证书包不是可读的非空普通文件"
		copyscripts_ca_install_status=1
	else
		# Keep the OpenSSL CApath entries as well as the flat CA bundle. Validate
		# the entire top-level certs payload before publishing any of its files.
		for copyscripts_ca_entry in "$copyscripts_ca_stage_certs"/* "$copyscripts_ca_stage_certs"/.[!.]* "$copyscripts_ca_stage_certs"/..?*; do
			[ -e "$copyscripts_ca_entry" ] || [ -L "$copyscripts_ca_entry" ] || continue
			if [ -L "$copyscripts_ca_entry" ]; then
				# BusyBox READLINK is disabled in this firmware. Resolve identity
				# without reading link text: a CApath link must refer to one of
				# the staged, non-symlink regular certificate files.
				copyscripts_ca_link_target_found=0
				for copyscripts_ca_candidate in "$copyscripts_ca_stage_certs"/* "$copyscripts_ca_stage_certs"/.[!.]* "$copyscripts_ca_stage_certs"/..?*; do
					[ -e "$copyscripts_ca_candidate" ] || continue
					[ -L "$copyscripts_ca_candidate" ] && continue
					[ -f "$copyscripts_ca_candidate" ] || continue
					if [ "$copyscripts_ca_entry" -ef "$copyscripts_ca_candidate" ]; then
						copyscripts_ca_link_target_found=1
						break
					fi
				done
				if [ "$copyscripts_ca_link_target_found" -ne 1 ]; then
					logger -t "启动脚本" "CA 哈希链接必须指向暂存目录内的普通证书文件：$copyscripts_ca_entry"
					copyscripts_ca_install_status=1
					break
				fi
				copyscripts_ca_link_info=$(stat -c '%u %h' "$copyscripts_ca_entry") || copyscripts_ca_install_status=1
				if [ "$copyscripts_ca_install_status" -eq 0 ]; then
					set -- $copyscripts_ca_link_info
					if [ "$#" -ne 2 ] || [ "$1" != "$copyscripts_ca_uid" ] || [ "$2" != 1 ]; then
						logger -t "启动脚本" "CA 哈希链接所有者或链接数不可信：$copyscripts_ca_entry"
						copyscripts_ca_install_status=1
						break
					fi
				fi
			elif [ -f "$copyscripts_ca_entry" ]; then
				if [ ! -s "$copyscripts_ca_entry" ] || [ ! -r "$copyscripts_ca_entry" ]; then
					logger -t "启动脚本" "CA 目录包含空或不可读文件：$copyscripts_ca_entry"
					copyscripts_ca_install_status=1
					break
				fi
				copyscripts_ca_entry_info=$(stat -c '%u %a %h' "$copyscripts_ca_entry") || copyscripts_ca_install_status=1
				if [ "$copyscripts_ca_install_status" -eq 0 ]; then
					set -- $copyscripts_ca_entry_info
					if [ "$#" -ne 3 ] || [ "$1" != "$copyscripts_ca_uid" ] || [ "$3" != 1 ]; then
						logger -t "启动脚本" "CA 文件所有者或链接数不可信：$copyscripts_ca_entry"
						copyscripts_ca_install_status=1
						break
					fi
					copyscripts_ca_entry_mode=$((0$2))
					if [ $((copyscripts_ca_entry_mode & 0022)) -ne 0 ]; then
						logger -t "启动脚本" "CA 文件可被组或其他用户写入：$copyscripts_ca_entry"
						copyscripts_ca_install_status=1
						break
					fi
				fi
			else
				logger -t "启动脚本" "CA 目录包含不支持的特殊文件或子目录：$copyscripts_ca_entry"
				copyscripts_ca_install_status=1
				break
			fi
		done
	fi

	if [ "$copyscripts_ca_install_status" -eq 0 ]; then
		# Preflight every destination so a directory/special-file collision
		# cannot leave a partially merged trust store.
		for copyscripts_ca_entry in "$copyscripts_ca_stage_certs"/* "$copyscripts_ca_stage_certs"/.[!.]* "$copyscripts_ca_stage_certs"/..?*; do
			[ -e "$copyscripts_ca_entry" ] || [ -L "$copyscripts_ca_entry" ] || continue
			copyscripts_ca_entry_name=${copyscripts_ca_entry##*/}
			copyscripts_ca_destination="$copyscripts_ca_certs_dir/$copyscripts_ca_entry_name"
			if [ -e "$copyscripts_ca_destination" ] && [ ! -f "$copyscripts_ca_destination" ] && [ ! -L "$copyscripts_ca_destination" ]; then
				logger -t "启动脚本" "CA 发布目标不是普通文件：$copyscripts_ca_destination"
				copyscripts_ca_install_status=1
				break
			fi
		done
	fi

	if [ "$copyscripts_ca_install_status" -eq 0 ]; then
		# Revalidate the live parents, then atomically publish regular files
		# before their relative hash links. The live certs directory's owner
		# and mode are never replaced by archive-controlled directory metadata.
		if [ -L "$copyscripts_cert_dir" ] || [ ! -d "$copyscripts_cert_dir" ] ||
		   [ -L "$copyscripts_ca_certs_dir" ] || [ ! -d "$copyscripts_ca_certs_dir" ]; then
			logger -t "启动脚本" "CA 证书 live 目录在暂存期间发生变化"
			copyscripts_ca_install_status=1
		fi
	fi

	if [ "$copyscripts_ca_install_status" -eq 0 ]; then
		# Pre-create a private journal for every staged leaf before changing the
		# live trust store. Marker filenames preserve arbitrary certificate names.
		if ! (umask 077; mkdir "$copyscripts_ca_backup_dir" &&
		      mkdir "$copyscripts_ca_journal_dir" &&
		      mkdir "$copyscripts_ca_restored_dir"); then
			logger -t "启动脚本" "无法分配 CA 发布回滚目录"
			copyscripts_ca_install_status=1
		fi
	fi
	if [ "$copyscripts_ca_install_status" -eq 0 ]; then
		for copyscripts_ca_entry in "$copyscripts_ca_stage_certs"/* "$copyscripts_ca_stage_certs"/.[!.]* "$copyscripts_ca_stage_certs"/..?*; do
			[ -e "$copyscripts_ca_entry" ] || [ -L "$copyscripts_ca_entry" ] || continue
			copyscripts_ca_entry_name=${copyscripts_ca_entry##*/}
			if ! (umask 077; : > "$copyscripts_ca_journal_dir/$copyscripts_ca_entry_name"); then
				logger -t "启动脚本" "无法记录 CA 发布回滚条目：$copyscripts_ca_entry_name"
				copyscripts_ca_install_status=1
				break
			fi
		done
	fi
	if [ "$copyscripts_ca_install_status" -eq 0 ]; then
		copyscripts_ca_rollback_required=1
	fi
	if [ "$copyscripts_ca_install_status" -eq 0 ]; then
		for copyscripts_ca_entry in "$copyscripts_ca_stage_certs"/* "$copyscripts_ca_stage_certs"/.[!.]* "$copyscripts_ca_stage_certs"/..?*; do
			[ -e "$copyscripts_ca_entry" ] || [ -L "$copyscripts_ca_entry" ] || continue
			[ -L "$copyscripts_ca_entry" ] && continue
			copyscripts_ca_entry_name=${copyscripts_ca_entry##*/}
			copyscripts_ca_destination="$copyscripts_ca_certs_dir/$copyscripts_ca_entry_name"
			copyscripts_ca_backup="$copyscripts_ca_backup_dir/$copyscripts_ca_entry_name"
			if [ -e "$copyscripts_ca_destination" ] || [ -L "$copyscripts_ca_destination" ]; then
				if ! mv -fT "$copyscripts_ca_destination" "$copyscripts_ca_backup"; then
					logger -t "启动脚本" "无法暂存原 CA 证书文件：$copyscripts_ca_entry_name"
					copyscripts_ca_install_status=1
					break
				fi
			fi
			if ! mv -fT "$copyscripts_ca_entry" "$copyscripts_ca_destination"; then
				logger -t "启动脚本" "无法原子发布 CA 证书文件：$copyscripts_ca_entry_name"
				copyscripts_ca_install_status=1
				break
			fi
		done
	fi
	if [ "$copyscripts_ca_install_status" -eq 0 ]; then
		for copyscripts_ca_entry in "$copyscripts_ca_stage_certs"/* "$copyscripts_ca_stage_certs"/.[!.]* "$copyscripts_ca_stage_certs"/..?*; do
			[ -L "$copyscripts_ca_entry" ] || continue
			copyscripts_ca_entry_name=${copyscripts_ca_entry##*/}
			copyscripts_ca_destination="$copyscripts_ca_certs_dir/$copyscripts_ca_entry_name"
			copyscripts_ca_backup="$copyscripts_ca_backup_dir/$copyscripts_ca_entry_name"
			if [ -e "$copyscripts_ca_destination" ] || [ -L "$copyscripts_ca_destination" ]; then
				if ! mv -fT "$copyscripts_ca_destination" "$copyscripts_ca_backup"; then
					logger -t "启动脚本" "无法暂存原 CA 哈希链接：$copyscripts_ca_entry_name"
					copyscripts_ca_install_status=1
					break
				fi
			fi
			if ! mv -fT "$copyscripts_ca_entry" "$copyscripts_ca_destination"; then
				logger -t "启动脚本" "无法原子发布 CA 哈希链接：$copyscripts_ca_entry_name"
				copyscripts_ca_install_status=1
				break
			fi
		done
	fi

	if [ "$copyscripts_ca_install_status" -ne 0 ] &&
	   [ "$copyscripts_ca_rollback_required" -eq 1 ]; then
		if ! rollback_ca_trust_stage "$copyscripts_ca_stage_certs" \
			"$copyscripts_ca_certs_dir" "$copyscripts_ca_backup_dir" \
			"$copyscripts_ca_journal_dir" "$copyscripts_ca_restored_dir"; then
			logger -t "启动脚本" "CA 发布回滚不完整；保留原件和暂存目录供恢复：$copyscripts_ca_stage_dir"
			copyscripts_ca_rollback_failed=1
		else
			copyscripts_ca_rollback_required=0
		fi
	fi
	if [ "$copyscripts_ca_rollback_failed" -eq 0 ]; then
		if ! cleanup_ca_trust_stage "$copyscripts_ca_stage_dir"; then
			copyscripts_ca_install_status=1
		fi
	fi
	if [ "$copyscripts_ca_install_status" -ne 0 ]; then
		return 1
	fi
	return 0
}
# Copy a factory default only into a regular, non-symlink storage path.
# Stage beside the target and link without replacing a concurrent destination;
# this prevents a dangling destination symlink from redirecting a root write.
# Only create direct children of /etc/storage after validating the root and path.
ensure_storage_subdir() {
	if [ "$#" -ne 1 ]; then
		logger -t "启动脚本" "存储子目录参数无效"
		copyscripts_seed_status=1
		return 1
	fi
	copyscripts_directory_path=$1
	copyscripts_storage_root=/etc/storage
	case "$copyscripts_directory_path" in
		"$copyscripts_storage_root"/*) ;;
		*)
			logger -t "启动脚本" "拒绝存储目录之外的子目录：$copyscripts_directory_path"
			copyscripts_seed_status=1
			return 1
			;;
	esac
	copyscripts_parent_dir=${copyscripts_directory_path%/*}
	copyscripts_directory_name=${copyscripts_directory_path##*/}
	if [ "$copyscripts_parent_dir" != "$copyscripts_storage_root" ]; then
		logger -t "启动脚本" "存储子目录必须是存储根的直接子目录：$copyscripts_directory_path"
		copyscripts_seed_status=1
		return 1
	fi
	case "$copyscripts_directory_name" in
		""|"."|"..")
			logger -t "启动脚本" "存储子目录名称无效：$copyscripts_directory_path"
			copyscripts_seed_status=1
			return 1
			;;
	esac
	if ! ensure_trusted_child_directory "$copyscripts_directory_path"; then
		logger -t "启动脚本" "存储子目录创建失败或路径不可信：$copyscripts_directory_path"
		copyscripts_seed_status=1
		return 1
	fi
	return 0
}

cleanup_seed_storage_stage() {
	copyscripts_cleanup_stage_dir=$1
	copyscripts_cleanup_stage_file=$2
	copyscripts_cleanup_stage_status=0

	if [ -n "$copyscripts_cleanup_stage_dir" ]; then
		if [ -L "$copyscripts_cleanup_stage_dir" ] ||
		   { [ -e "$copyscripts_cleanup_stage_dir" ] &&
		     [ ! -d "$copyscripts_cleanup_stage_dir" ]; }; then
			logger -t "启动脚本" "默认文件暂存目录发生变化：$copyscripts_cleanup_stage_dir"
			return 1
		fi
	fi
	if [ -n "$copyscripts_cleanup_stage_dir" ] &&
	   [ -d "$copyscripts_cleanup_stage_dir" ] &&
	   [ ! -L "$copyscripts_cleanup_stage_dir" ] &&
	   [ -n "$copyscripts_cleanup_stage_file" ]; then
		if [ -L "$copyscripts_cleanup_stage_file" ] ||
		   { [ -e "$copyscripts_cleanup_stage_file" ] &&
		     [ ! -f "$copyscripts_cleanup_stage_file" ]; }; then
			logger -t "启动脚本" "默认文件暂存目标不是普通文件：$copyscripts_cleanup_stage_file"
			copyscripts_cleanup_stage_status=1
		elif { [ -e "$copyscripts_cleanup_stage_file" ] ||
		       [ -L "$copyscripts_cleanup_stage_file" ]; } &&
		     ! rm -f "$copyscripts_cleanup_stage_file"; then
			logger -t "启动脚本" "默认文件暂存清理失败：$copyscripts_cleanup_stage_file"
			copyscripts_cleanup_stage_status=1
		fi
	fi
	if [ -n "$copyscripts_cleanup_stage_dir" ] &&
	   [ -d "$copyscripts_cleanup_stage_dir" ] &&
	   [ ! -L "$copyscripts_cleanup_stage_dir" ] &&
	   ! rmdir "$copyscripts_cleanup_stage_dir"; then
		logger -t "启动脚本" "默认文件暂存目录清理失败：$copyscripts_cleanup_stage_dir"
		copyscripts_cleanup_stage_status=1
	fi
	return "$copyscripts_cleanup_stage_status"
}

seed_storage_file() {
	copyscripts_source_path=$1
	copyscripts_destination_path=$2
	copyscripts_file_mode=$3
	copyscripts_enforce_existing_mode=${4:-0}
	copyscripts_storage_root=/etc/storage

	case "$copyscripts_enforce_existing_mode" in
		0|1) ;;
		*)
			logger -t "启动脚本" "默认文件权限策略无效：$copyscripts_destination_path"
			copyscripts_seed_status=1
			return 1
			;;
	esac
	case "$copyscripts_destination_path" in
		"$copyscripts_storage_root"/*) ;;
		*)
			logger -t "启动脚本" "拒绝存储目录之外的默认文件目标：$copyscripts_destination_path"
			copyscripts_seed_status=1
			return 1
			;;
	esac

	# A string prefix alone is not a path boundary: /etc/storage/../tmp is
	# still under the textual prefix but resolves outside the trusted root.
	# Only root-level leaves and one validated direct-child directory are used
	# by the packaged defaults; reject dot segments and deeper parent paths.
	copyscripts_destination_leaf=${copyscripts_destination_path##*/}
	case "$copyscripts_destination_leaf" in
		""|"."|"..")
			logger -t "启动脚本" "默认文件目标叶名称无效：$copyscripts_destination_path"
			copyscripts_seed_status=1
			return 1
			;;
	esac
	copyscripts_parent_dir=${copyscripts_destination_path%/*}
	if [ "$copyscripts_parent_dir" != "$copyscripts_storage_root" ]; then
		case "$copyscripts_parent_dir" in
			"$copyscripts_storage_root"/*)
				copyscripts_parent_component=${copyscripts_parent_dir#"$copyscripts_storage_root"/}
				;;
			*)
				logger -t "启动脚本" "默认文件父路径逃逸存储目录：$copyscripts_parent_dir"
				copyscripts_seed_status=1
				return 1
				;;
		esac
		case "$copyscripts_parent_component" in
			""|"."|".."|*/*)
				logger -t "启动脚本" "默认文件父路径必须是存储根或其直接子目录：$copyscripts_parent_dir"
				copyscripts_seed_status=1
				return 1
				;;
		esac
	fi
	if [ -L "$copyscripts_storage_root" ] || [ ! -d "$copyscripts_storage_root" ]; then
		logger -t "启动脚本" "存储目录不是可信目录：$copyscripts_storage_root"
		copyscripts_seed_status=1
		return 1
	fi

	# A private 0700 credential file is not safe when an untrusted user can
	# rename its directory entry. Validate both /etc and /etc/storage before
	# seeding the root-executed FRP script.
	if [ "$copyscripts_enforce_existing_mode" = "1" ]; then
		copyscripts_storage_uid=$(id -u) || {
			logger -t "启动脚本" "无法验证敏感存储目录所有者"
			copyscripts_seed_status=1
			return 1
		}
		copyscripts_storage_parent=${copyscripts_storage_root%/*}
		for copyscripts_trusted_dir in "$copyscripts_storage_parent" "$copyscripts_storage_root"; do
			if [ -L "$copyscripts_trusted_dir" ] || [ ! -d "$copyscripts_trusted_dir" ]; then
				logger -t "启动脚本" "拒绝不可信敏感存储目录：$copyscripts_trusted_dir"
				copyscripts_seed_status=1
				return 1
			fi
			copyscripts_trusted_dir_info=$(stat -c '%u %a' "$copyscripts_trusted_dir") || {
				logger -t "启动脚本" "无法验证敏感存储目录元数据：$copyscripts_trusted_dir"
				copyscripts_seed_status=1
				return 1
			}
			set -- $copyscripts_trusted_dir_info
			if [ "$#" -ne 2 ] || [ "$1" != "$copyscripts_storage_uid" ]; then
				logger -t "启动脚本" "敏感存储目录所有者不可信：$copyscripts_trusted_dir"
				copyscripts_seed_status=1
				return 1
			fi
			copyscripts_trusted_dir_mode=$((0$2))
			if [ $((copyscripts_trusted_dir_mode & 0022)) -ne 0 ]; then
				logger -t "启动脚本" "敏感存储目录可被组或其他用户写入：$copyscripts_trusted_dir"
				copyscripts_seed_status=1
				return 1
			fi
		done
	fi

	if [ -L "$copyscripts_parent_dir" ] || [ ! -d "$copyscripts_parent_dir" ]; then
		logger -t "启动脚本" "拒绝非目录或符号链接父路径：$copyscripts_parent_dir"
		copyscripts_seed_status=1
		return 1
	fi
	if [ -L "$copyscripts_destination_path" ]; then
		logger -t "启动脚本" "拒绝符号链接形式的默认文件目标：$copyscripts_destination_path"
		copyscripts_seed_status=1
		return 1
	fi
	if [ -e "$copyscripts_destination_path" ]; then
		if [ ! -f "$copyscripts_destination_path" ]; then
			logger -t "启动脚本" "拒绝非普通文件默认目标：$copyscripts_destination_path"
			copyscripts_seed_status=1
			return 1
		fi
		if [ "$copyscripts_enforce_existing_mode" = "1" ]; then
			# chmod follows hard links. Sensitive seeded credentials must be
			# owned by this privileged writer and have no alternate name.
			copyscripts_existing_uid=$(id -u) || {
				copyscripts_seed_status=1
				return 1
			}
			copyscripts_existing_info=$(stat -c '%u %h' "$copyscripts_destination_path") || {
				logger -t "启动脚本" "无法验证现有敏感默认文件元数据：$copyscripts_destination_path"
				copyscripts_seed_status=1
				return 1
			}
			set -- $copyscripts_existing_info
			if [ "$#" -ne 2 ] || [ "$1" != "$copyscripts_existing_uid" ] || [ "$2" != 1 ]; then
				logger -t "启动脚本" "现有敏感默认文件所有者或链接数不可信：$copyscripts_destination_path"
				copyscripts_seed_status=1
				return 1
			fi
			if ! chmod "$copyscripts_file_mode" "$copyscripts_destination_path"; then
				logger -t "启动脚本" "默认文件权限修复失败：$copyscripts_destination_path"
				copyscripts_seed_status=1
				return 1
			fi
		fi
		return 0
	fi

	# Firmware BusyBox deliberately omits CONFIG_MKTEMP. Allocate a bounded,
	# private sibling directory with mkdir, then publish from the same filesystem.
	copyscripts_stage_attempt=0
	copyscripts_stage_dir=
	while [ "$copyscripts_stage_attempt" -lt 16 ]; do
		copyscripts_candidate_dir="${copyscripts_destination_path}.stage.$$.$copyscripts_stage_attempt"
		if (umask 077; mkdir "$copyscripts_candidate_dir") 2>/dev/null; then
			copyscripts_stage_dir=$copyscripts_candidate_dir
			break
		fi
		copyscripts_stage_attempt=$((copyscripts_stage_attempt + 1))
	done
	if [ -z "$copyscripts_stage_dir" ]; then
		logger -t "启动脚本" "无法分配默认文件私有暂存目录：$copyscripts_destination_path"
		copyscripts_seed_status=1
		return 1
	fi

	copyscripts_staged_path="$copyscripts_stage_dir/file"
	if [ -L "$copyscripts_stage_dir" ] || [ ! -d "$copyscripts_stage_dir" ] ||
	   [ -e "$copyscripts_staged_path" ] || [ -L "$copyscripts_staged_path" ]; then
		logger -t "启动脚本" "默认文件暂存路径发生变化：$copyscripts_stage_dir"
		if ! cleanup_seed_storage_stage "$copyscripts_stage_dir" ""; then
			logger -t "启动脚本" "无法清理异常暂存目录：$copyscripts_stage_dir"
		fi
		copyscripts_seed_status=1
		return 1
	fi
	if ! (umask 077; set -C; : > "$copyscripts_staged_path"); then
		if ! cleanup_seed_storage_stage "$copyscripts_stage_dir" ""; then
			logger -t "启动脚本" "无法清理未创建文件的暂存目录：$copyscripts_stage_dir"
		fi
		logger -t "启动脚本" "无法创建默认文件私有暂存：$copyscripts_destination_path"
		copyscripts_seed_status=1
		return 1
	fi
	if ! cat "$copyscripts_source_path" > "$copyscripts_staged_path"; then
		if ! cleanup_seed_storage_stage "$copyscripts_stage_dir" "$copyscripts_staged_path"; then
			logger -t "启动脚本" "无法清理失败的默认文件暂存：$copyscripts_stage_dir"
		fi
		logger -t "启动脚本" "默认文件复制失败：$copyscripts_destination_path"
		copyscripts_seed_status=1
		return 1
	fi
	if ! chmod "$copyscripts_file_mode" "$copyscripts_staged_path"; then
		if ! cleanup_seed_storage_stage "$copyscripts_stage_dir" "$copyscripts_staged_path"; then
			logger -t "启动脚本" "无法清理未设置权限的默认文件暂存：$copyscripts_stage_dir"
		fi
		logger -t "启动脚本" "默认文件权限设置失败：$copyscripts_destination_path"
		copyscripts_seed_status=1
		return 1
	fi
	if ! ln "$copyscripts_staged_path" "$copyscripts_destination_path"; then
		if [ -L "$copyscripts_destination_path" ] || [ ! -f "$copyscripts_destination_path" ]; then
			if ! cleanup_seed_storage_stage "$copyscripts_stage_dir" "$copyscripts_staged_path"; then
				logger -t "启动脚本" "无法清理拒绝发布的默认文件暂存：$copyscripts_stage_dir"
			fi
			logger -t "启动脚本" "默认文件目标在发布时发生变化：$copyscripts_destination_path"
			copyscripts_seed_status=1
			return 1
		fi
		# A concurrent regular-file publisher wins only after its inode is
		# revalidated. chmod follows hard links, so repeat owner/nlink checks
		# after ln reports EEXIST before changing a sensitive target's mode.
		if [ "$copyscripts_enforce_existing_mode" = "1" ]; then
			copyscripts_race_mode_status=0
			copyscripts_race_uid=$(id -u) || copyscripts_race_mode_status=1
			if [ "$copyscripts_race_mode_status" -eq 0 ]; then
				copyscripts_race_info=$(stat -c '%u %h' "$copyscripts_destination_path") ||
					copyscripts_race_mode_status=1
			fi
			if [ "$copyscripts_race_mode_status" -eq 0 ]; then
				set -- $copyscripts_race_info
				if [ "$#" -ne 2 ] || [ "$1" != "$copyscripts_race_uid" ] || [ "$2" != 1 ]; then
					copyscripts_race_mode_status=1
				fi
			fi
			if [ "$copyscripts_race_mode_status" -eq 0 ] &&
			   ! chmod "$copyscripts_file_mode" "$copyscripts_destination_path"; then
				copyscripts_race_mode_status=1
			fi
			if [ "$copyscripts_race_mode_status" -ne 0 ]; then
				if ! cleanup_seed_storage_stage "$copyscripts_stage_dir" "$copyscripts_staged_path"; then
					logger -t "启动脚本" "无法清理不可信并发发布后的默认文件暂存：$copyscripts_stage_dir"
				fi
				logger -t "启动脚本" "拒绝所有者或硬链接状态不可信的并发敏感默认文件：$copyscripts_destination_path"
				copyscripts_seed_status=1
				return 1
			fi
		fi
	fi
	if ! cleanup_seed_storage_stage "$copyscripts_stage_dir" "$copyscripts_staged_path"; then
		logger -t "启动脚本" "默认文件暂存清理失败：$copyscripts_stage_dir"
		copyscripts_seed_status=1
		return 1
	fi
	return 0
}
# Keep unrelated boot-time script seeding intact, but report a broken trust
# store to rc.c so the failure cannot be mistaken for successful preparation.
copyscripts_ca_status=0
copyscripts_seed_status=0
if ! install_ca_trust_store; then
	copyscripts_ca_status=1
fi
seed_storage_file "/etc_ro/koolproxy_rules_script.sh" "/etc/storage/koolproxy_rules_script.sh" 755

seed_storage_file "/etc_ro/koolproxy_rules_list.sh" "/etc/storage/koolproxy_rules_list.sh" 755

seed_storage_file "/etc_ro/ad_config_script.sh" "/etc/storage/ad_config_script.sh" 755

# The persistent FRP script contains tokens and dashboard credentials.
# Use exclusive no-follow publication and restore mode 0700 on existing copies.
frp_script_path="/etc/storage/frp_script.sh"
seed_storage_file "/etc_ro/frp_script.sh" "$frp_script_path" 700 1
seed_storage_file "/etc_ro/caddy_script.sh" "/etc/storage/caddy_script.sh" 755

seed_storage_file "/etc_ro/smartdns_address.conf" "/etc/storage/smartdns_address.conf" 755

seed_storage_file "/etc_ro/smartdns_blacklist-ip.conf" "/etc/storage/smartdns_blacklist-ip.conf" 755

seed_storage_file "/etc_ro/smartdns_whitelist-ip.conf" "/etc/storage/smartdns_whitelist-ip.conf" 755

seed_storage_file "/etc_ro/smartdns_custom.conf" "/etc/storage/smartdns_custom.conf" 755

ddns_script_path="/etc/storage/ddns_script.sh"
seed_storage_file "/etc_ro/ddns_script.sh" "$ddns_script_path" 755
seed_storage_file "/etc_ro/adbyby_adblack.sh" "/etc/storage/adbyby_adblack.sh" 755

seed_storage_file "/etc_ro/adbyby_adesc.sh" "/etc/storage/adbyby_adesc.sh" 755

seed_storage_file "/etc_ro/adbyby_adhost.sh" "/etc/storage/adbyby_adhost.sh" 755

seed_storage_file "/etc_ro/adbyby_host.sh" "/etc/storage/adbyby_host.sh" 755

seed_storage_file "/etc_ro/adbyby_blockip.sh" "/etc/storage/adbyby_blockip.sh" 755

seed_storage_file "/etc_ro/adbyby_rules.sh" "/etc/storage/adbyby_rules.sh" 755

seed_storage_file "/etc_ro/ss_dlink.sh" "/etc/storage/ss_dlink.sh" 755

seed_storage_file "/etc_ro/ss_dom.sh" "/etc/storage/ss_dom.sh" 755

seed_storage_file "/etc_ro/uss_dom.sh" "/etc/storage/uss_dom.sh" 755

seed_storage_file "/etc_ro/ss_ip.sh" "/etc/storage/ss_ip.sh" 755

seed_storage_file "/etc_ro/ss_lan_bip.sh" "/etc/storage/ss_lan_bip.sh" 755

seed_storage_file "/etc_ro/ss_lan_gmip.sh" "/etc/storage/ss_lan_gmip.sh" 755

seed_storage_file "/etc_ro/ss_lan_ip.sh" "/etc/storage/ss_lan_ip.sh" 755

seed_storage_file "/etc_ro/ss_wan_ip.sh" "/etc/storage/ss_wan_ip.sh" 755

ensure_storage_subdir "/etc/storage/dnsmasq.oversea"
seed_storage_file "/etc_ro/oversea_list.conf" "/etc/storage/dnsmasq.oversea/oversea_list.conf" 755
ensure_storage_subdir "/etc/storage/gfwlist"
seed_storage_file "/etc_ro/gfwlist_list.conf" "/etc/storage/gfwlist/gfwlist_list.conf" 755

if [ "$copyscripts_ca_status" -ne 0 ] || [ "$copyscripts_seed_status" -ne 0 ]; then
	exit 1
fi
exit 0
