#!/bin/sh
#20200426 chongshengB
#20210410 xumng123

# Keep persistent identity and derived network configuration private.
umask 077
PROG=/usr/bin/zerotier-one
PROGCLI=/usr/bin/zerotier-cli
PROGIDT=/usr/bin/zerotier-idtool
config_path="/etc/storage/zerotier-one"
PLANET="/etc/storage/planet"
ZT_READY_TIMEOUT=30
ZT_MAX_STATIC_ROUTES=64
ZT_PROC_ROOT=${ZT_PROC_ROOT:-/proc}
ZT_LIFECYCLE_LOCK_FILE=${ZT_LIFECYCLE_LOCK_FILE:-/var/lock/zerotier/lifecycle.lock}
zt0=""
ip_segment=""
zt_firewall_state_checkpoint_loaded=0
zerotier_prepare_config_directory() {
	if [ -L "$config_path" ] ||
	   { [ -e "$config_path" ] && [ ! -d "$config_path" ]; }; then
		logger -t "zerotier" "ZeroTier配置路径不是安全目录"
		return 1
	fi
	if ! mkdir -p "$config_path" || ! chmod 700 "$config_path"; then
		logger -t "zerotier" "无法创建/保护ZeroTier配置目录"
		return 1
	fi

	zt_network_dir="$config_path/networks.d"
	if [ -L "$zt_network_dir" ] ||
	   { [ -e "$zt_network_dir" ] && [ ! -d "$zt_network_dir" ]; }; then
		logger -t "zerotier" "ZeroTier networks.d 路径不是安全目录"
		return 1
	fi
	if ! mkdir -p "$zt_network_dir" || ! chmod 700 "$zt_network_dir"; then
		logger -t "zerotier" "无法创建/保护ZeroTier networks.d目录"
		return 1
	fi
	return 0
}

# Generate/derive identity material privately, then publish each verified file
# with a same-filesystem rename so neither destination is written in-place.
# Private same-filesystem staging using exclusive mkdir and bounded names.
# The calling shell PID comes from procfs; the helper never runs in a subshell.
zerotier_create_private_stage_dir() {
	[ "$#" -eq 2 ] || return 1
	ZT_PRIVATE_STAGE_DIR=
	zt_stage_parent="$1"
	zt_stage_prefix="$2"
	case "$zt_stage_prefix" in
		''|*[!A-Za-z0-9_-]*) return 1 ;;
	esac
	[ -d "$zt_stage_parent" ] && [ ! -L "$zt_stage_parent" ] || return 1
	zt_stage_saved_umask=$(umask) || return $?
	if umask 077; then :; else return $?; fi
	if IFS=' ' read -r zt_stage_pid _ < /proc/self/stat; then
		:
	else
		zt_stage_status=$?
		umask "$zt_stage_saved_umask" || :
		return "$zt_stage_status"
	fi
	case "$zt_stage_pid" in
		''|*[!0123456789]*)
			umask "$zt_stage_saved_umask" || :
			return 1
			;;
	esac
	zt_stage_attempt=0
	while [ "$zt_stage_attempt" -lt 32 ]; do
		zt_stage_candidate="$zt_stage_parent/.$zt_stage_prefix.$zt_stage_pid.$zt_stage_attempt"
		if mkdir "$zt_stage_candidate" 2>/dev/null; then
			if umask "$zt_stage_saved_umask"; then
				:
			else
				zt_stage_status=$?
				rmdir "$zt_stage_candidate" 2>/dev/null || :
				return "$zt_stage_status"
			fi
			ZT_PRIVATE_STAGE_DIR="$zt_stage_candidate"
			return 0
		else
			zt_stage_status=$?
			if [ ! -e "$zt_stage_candidate" ] && [ ! -L "$zt_stage_candidate" ]; then
				umask "$zt_stage_saved_umask" || :
				return "$zt_stage_status"
			fi
		fi
		zt_stage_attempt=$((zt_stage_attempt + 1))
	done
	umask "$zt_stage_saved_umask" || return $?
	return 1
}

zerotier_cleanup_private_stage_file() {
	[ "$#" -eq 2 ] || return 1
	zt_cleanup_stage_file="$1"
	zt_cleanup_stage_dir="$2"
	[ -n "$zt_cleanup_stage_dir" ] && [ -d "$zt_cleanup_stage_dir" ] &&
		[ ! -L "$zt_cleanup_stage_dir" ] || return 1
	if [ -n "$zt_cleanup_stage_file" ]; then
		[ "${zt_cleanup_stage_file%/*}" = "$zt_cleanup_stage_dir" ] || return 1
	fi
	zt_cleanup_status=0
	if [ -n "$zt_cleanup_stage_file" ] &&
	   { [ -e "$zt_cleanup_stage_file" ] || [ -L "$zt_cleanup_stage_file" ]; }; then
		if rm -f "$zt_cleanup_stage_file"; then :; else zt_cleanup_status=$?; fi
	fi
	if rmdir "$zt_cleanup_stage_dir"; then
		:
	else
		zt_cleanup_dir_status=$?
		[ "$zt_cleanup_status" -ne 0 ] || zt_cleanup_status=$zt_cleanup_dir_status
	fi
	return "$zt_cleanup_status"
}

zerotier_prepare_identity() {
	(
		umask 077
		[ -d "$config_path" ] && [ ! -L "$config_path" ] || exit 1
		zerotier_create_private_stage_dir "$config_path" identity || exit 1
		zt_identity_tmp_dir="$ZT_PRIVATE_STAGE_DIR"
		zt_identity_secret_tmp="$zt_identity_tmp_dir/identity.secret"
		zt_identity_public_tmp="$zt_identity_tmp_dir/identity.public"
		zt_identity_secret_backup="$zt_identity_tmp_dir/identity.secret.previous"
		zt_identity_public_backup="$zt_identity_tmp_dir/identity.public.previous"
		zt_identity_original_secret="$secret"
		zt_identity_secret_had_original=0
		zt_identity_public_had_original=0
		zt_identity_transaction_active=1
		zt_identity_preserve_backup=0

		# Recover either half of a partially published pair before discarding
		# the private staging directory. A missing original is restored by unlink.
		zerotier_identity_cleanup() {
			zt_identity_exit_status="$1"
			zt_identity_rollback_status=0
			if [ "$zt_identity_transaction_active" = "1" ]; then
				if [ ! -e "$zt_identity_secret_tmp" ]; then
					if [ "$zt_identity_secret_had_original" = "1" ]; then
						mv -fT "$zt_identity_secret_backup" "$config_path/identity.secret" ||
							zt_identity_rollback_status=1
					else
						rm -f "$config_path/identity.secret" ||
							zt_identity_rollback_status=1
					fi
				fi
				if [ ! -e "$zt_identity_public_tmp" ]; then
					if [ "$zt_identity_public_had_original" = "1" ]; then
						mv -fT "$zt_identity_public_backup" "$config_path/identity.public" ||
							zt_identity_rollback_status=1
					else
						rm -f "$config_path/identity.public" ||
							zt_identity_rollback_status=1
					fi
				fi
			fi

			if [ "$zt_identity_rollback_status" != "0" ]; then
				zt_identity_preserve_backup=1
				logger -t "zerotier" "身份文件回滚未完成；保留私有恢复目录: $zt_identity_tmp_dir"
			fi
			if [ "$zt_identity_preserve_backup" != "1" ]; then
				if ! rm -rf "$zt_identity_tmp_dir"; then
					logger -t "zerotier" "身份暂存目录清理失败，请检查: $zt_identity_tmp_dir"
					zt_identity_exit_status=1
				fi
			fi
			return "$zt_identity_exit_status"
		}
		trap 'zt_identity_exit_status=$?; trap - EXIT; zerotier_identity_cleanup "$zt_identity_exit_status"; zt_identity_exit_status=$?; exit "$zt_identity_exit_status"' EXIT
		trap 'exit 1' HUP INT TERM

		if [ -z "$secret" ]; then
			logger -t "zerotier" "设备密匙为空,正在生成密匙,请稍后..."
			if ! "$PROGIDT" generate "$zt_identity_secret_tmp" "$zt_identity_public_tmp" >/dev/null; then
				logger -t "zerotier" "ZeroTier身份密匙生成失败"
				exit 1
			fi
			if [ ! -s "$zt_identity_secret_tmp" ] || [ ! -s "$zt_identity_public_tmp" ]; then
				logger -t "zerotier" "ZeroTier身份生成结果不完整"
				exit 1
			fi
			secret="$(cat "$zt_identity_secret_tmp")" || exit 1
			[ -n "$secret" ] || exit 1
		else
			logger -t "zerotier" "找到密匙,正在写入文件,请稍后..."
			if ! printf '%s\n' "$secret" > "$zt_identity_secret_tmp"; then
				exit 1
			fi
			if ! "$PROGIDT" getpublic "$zt_identity_secret_tmp" > "$zt_identity_public_tmp"; then
				logger -t "zerotier" "ZeroTier公钥派生失败"
				exit 1
			fi
		fi

		if [ ! -s "$zt_identity_secret_tmp" ] || [ ! -s "$zt_identity_public_tmp" ]; then
			logger -t "zerotier" "ZeroTier身份文件为空"
			exit 1
		fi
		for zt_identity_name in identity.secret identity.public; do
			zt_identity_dest="$config_path/$zt_identity_name"
			if [ -L "$zt_identity_dest" ] ||
			   { [ -e "$zt_identity_dest" ] && [ ! -f "$zt_identity_dest" ]; }; then
				logger -t "zerotier" "拒绝替换非普通身份文件: $zt_identity_name"
				exit 1
			fi
		done

		# Keep the generated pair recoverable until NVRAM persistence is known
		# to be durable. If both the commit and its compensation fail, the EXIT
		# handler restores the prior live pair but retains these private links.
		zt_identity_secret_recovery="$zt_identity_tmp_dir/identity.secret.generated"
		zt_identity_public_recovery="$zt_identity_tmp_dir/identity.public.generated"
		if ! ln "$zt_identity_secret_tmp" "$zt_identity_secret_recovery" ||
		   ! ln "$zt_identity_public_tmp" "$zt_identity_public_recovery"; then
			logger -t "zerotier" "无法保留新生成的身份恢复副本"
			exit 1
		fi

		# Retain same-filesystem hard links to both old files before changing
		# either destination. If links are unavailable, fail closed pre-publish.
		if [ -e "$config_path/identity.secret" ]; then
			if ! ln "$config_path/identity.secret" "$zt_identity_secret_backup"; then
				logger -t "zerotier" "无法备份原有身份密匙"
				exit 1
			fi
			zt_identity_secret_had_original=1
		fi
		if [ -e "$config_path/identity.public" ]; then
			if ! ln "$config_path/identity.public" "$zt_identity_public_backup"; then
				logger -t "zerotier" "无法备份原有身份公钥"
				exit 1
			fi
			zt_identity_public_had_original=1
		fi
		if ! chmod 600 "$zt_identity_secret_tmp" "$zt_identity_public_tmp"; then
			logger -t "zerotier" "无法限制ZeroTier身份文件权限"
			exit 1
		fi
		if ! mv -fT "$zt_identity_public_tmp" "$config_path/identity.public"; then
			logger -t "zerotier" "无法发布ZeroTier公钥文件"
			exit 1
		fi
		if ! mv -fT "$zt_identity_secret_tmp" "$config_path/identity.secret"; then
			logger -t "zerotier" "无法发布ZeroTier密匙文件"
			exit 1
		fi

		# Persist a newly generated secret only after both files are published.
		# On NVRAM failure, restore the original value and roll the file pair back.
		if [ -z "$zt_identity_original_secret" ]; then
			if ! nvram set zerotier_secret="$secret"; then
				logger -t "zerotier" "ZeroTier身份密匙写入NVRAM失败"
				if ! nvram set zerotier_secret="$zt_identity_original_secret" ||
				   ! nvram commit; then
					logger -t "zerotier" "ZeroTier NVRAM身份值回滚失败"
					zt_identity_preserve_backup=1
					logger -t "zerotier" "NVRAM身份值可能不确定；保留新身份恢复材料: $zt_identity_tmp_dir"
				fi
				exit 1
			fi
			if ! nvram commit; then
				logger -t "zerotier" "ZeroTier身份密匙持久化失败"
				if ! nvram set zerotier_secret="$zt_identity_original_secret" ||
				   ! nvram commit; then
					logger -t "zerotier" "ZeroTier NVRAM身份值回滚失败"
					zt_identity_preserve_backup=1
					logger -t "zerotier" "NVRAM身份值可能不确定；保留新身份恢复材料: $zt_identity_tmp_dir"
				fi
				exit 1
			fi
		fi

		zt_identity_transaction_active=0
		exit 0
	)
}

# Decode the NVRAM planet payload to a private same-directory stage and
# replace the live planet only after the decoder and file checks succeed.
zerotier_publish_planet_base64() {
	(
		umask 077
		zt_planet_target="$config_path/planet"
		if [ -L "$zt_planet_target" ] ||
		   { [ -e "$zt_planet_target" ] && [ ! -f "$zt_planet_target" ]; }; then
			logger -t "zerotier" "自定义planet目标不是安全普通文件"
			exit 1
		fi
		zerotier_create_private_stage_dir "$config_path" planet || exit 1
		zt_planet_stage_dir="$ZT_PRIVATE_STAGE_DIR"
		zt_planet_tmp="$zt_planet_stage_dir/planet"
		zerotier_planet_cleanup() {
			if zerotier_cleanup_private_stage_file "$zt_planet_tmp" "$zt_planet_stage_dir"; then
				return 0
			else
				zt_planet_cleanup_status=$?
				logger -t "zerotier" "planet暂存目录清理失败"
				return "$zt_planet_cleanup_status"
			fi
		}
		trap 'zt_planet_exit_status=$?; if zerotier_planet_cleanup; then :; else zt_planet_cleanup_status=$?; [ "$zt_planet_exit_status" -ne 0 ] || zt_planet_exit_status=1; fi; exit "$zt_planet_exit_status"' EXIT
		trap 'exit 1' HUP INT TERM
		if ! printf '%s' "$1" | base64 -d > "$zt_planet_tmp"; then
			logger -t "zerotier" "NVRAM中的planet数据不是有效base64"
			exit 1
		fi
		if [ ! -s "$zt_planet_tmp" ]; then
			logger -t "zerotier" "解码后的planet文件为空"
			exit 1
		fi
		if [ -L "$zt_planet_target" ] ||
		   { [ -e "$zt_planet_target" ] && [ ! -f "$zt_planet_target" ]; }; then
			logger -t "zerotier" "拒绝替换非普通planet目标"
			exit 1
		fi
		if ! chmod 600 "$zt_planet_tmp"; then
			logger -t "zerotier" "无法限制planet文件权限"
			exit 1
		fi
		if ! mv -fT "$zt_planet_tmp" "$zt_planet_target"; then
			logger -t "zerotier" "planet文件原子发布失败"
			exit 1
		fi
		zt_planet_tmp=""
		exit 0
	)
}

# Import an uploaded planet file with a rollback point for the persistent
# file and NVRAM value. Empty uploads explicitly remove the configured planet.
zerotier_import_planet_file() {
	(
		umask 077
		zt_planet_source="$1"
		zt_planet_target="$config_path/planet"
		if [ -L "$zt_planet_source" ] || [ ! -f "$zt_planet_source" ]; then
			logger -t "zerotier" "上传的planet必须是普通文件，且不能是符号链接"
			exit 1
		fi
		# Pin the uploaded leaf identity so privileged cleanup cannot unlink a
		# later upload that replaced this pathname during the import.
		zt_planet_source_identity=$(stat -c '%d:%i:%h:%u' "$zt_planet_source") || {
			logger -t "zerotier" "无法确认上传planet文件身份"
			exit 1
		}
		zerotier_planet_source_is_unchanged() {
			[ ! -L "$zt_planet_source" ] && [ -f "$zt_planet_source" ] || return 1
			zt_planet_source_current_identity=$(stat -c '%d:%i:%h:%u' "$zt_planet_source") || return $?
			[ "$zt_planet_source_current_identity" = "$zt_planet_source_identity" ]
		}
		# BusyBox 1.24 stat formats %y/%z at whole-second precision. Use its
		# configured MD5SUM applet so same-size writes in one second are seen.
		zt_planet_source_snapshot_checksum=$(md5sum "$zt_planet_source") || {
			logger -t "zerotier" "无法计算上传planet文件校验值"
			exit 1
		}
		zt_planet_source_snapshot_checksum=${zt_planet_source_snapshot_checksum%% *}
		zerotier_planet_source_snapshot_is_unchanged() {
			zerotier_planet_source_is_unchanged || return $?
			zt_planet_source_current_checksum=$(md5sum "$zt_planet_source") || return $?
			zt_planet_source_current_checksum=${zt_planet_source_current_checksum%% *}
			[ "$zt_planet_source_current_checksum" = "$zt_planet_source_snapshot_checksum" ]
		}
		if [ -L "$zt_planet_target" ] ||
		   { [ -e "$zt_planet_target" ] && [ ! -f "$zt_planet_target" ]; }; then
			logger -t "zerotier" "持久planet目标不是安全普通文件"
			exit 1
		fi
		zerotier_create_private_stage_dir "$config_path" planet-import || exit 1
		zt_planet_import_dir="$ZT_PRIVATE_STAGE_DIR"
		zt_planet_stage="$zt_planet_import_dir/planet.new"
		zt_planet_backup="$zt_planet_import_dir/planet.previous"
		zt_planet_encoded="$zt_planet_import_dir/planet.base64"
		zt_planet_old_value=""
		zt_planet_had_original=0
		zt_planet_delete_pending=0
		zt_planet_transaction_active=1
		zt_planet_preserve_backup=0

		zerotier_planet_import_cleanup() {
			zt_planet_exit_status="$1"
			zt_planet_rollback_status=0
			if [ "$zt_planet_transaction_active" = "1" ] &&
			   [ "$zt_planet_delete_pending" = "1" ]; then
				if [ "$zt_planet_had_original" = "1" ]; then
					if [ -e "$zt_planet_backup" ]; then
						ln -fT "$zt_planet_backup" "$zt_planet_target" ||
							zt_planet_rollback_status=1
					else
						zt_planet_rollback_status=1
					fi
				else
					rm -f "$zt_planet_target" || zt_planet_rollback_status=1
				fi
			fi
			if [ "$zt_planet_rollback_status" != "0" ]; then
				zt_planet_preserve_backup=1
				logger -t "zerotier" "planet文件回滚未完成；保留私有恢复目录: $zt_planet_import_dir"
			fi
			if [ "$zt_planet_preserve_backup" != "1" ]; then
				if ! rm -rf "$zt_planet_import_dir"; then
					logger -t "zerotier" "planet恢复目录清理失败，请检查: $zt_planet_import_dir"
					zt_planet_exit_status=1
				fi
			fi
			exit "$zt_planet_exit_status"
		}
		trap 'zerotier_planet_import_cleanup "$?"' EXIT
		trap 'exit 1' HUP INT TERM

		# Register cleanup before the first fallible operation after private stage allocation.
		zt_planet_old_value="$(nvram get_checked zerotier_planet)" || exit 1
		# Preserve the old NVRAM value for recovery if both flash commits fail.
		if ! printf '%s' "$zt_planet_old_value" > "$zt_planet_import_dir/planet.nvram.previous" ||
		   ! chmod 600 "$zt_planet_import_dir/planet.nvram.previous"; then
			logger -t "zerotier" "无法保存原有planet NVRAM恢复值"
			exit 1
		fi
		if [ -e "$zt_planet_target" ]; then
			if ! ln "$zt_planet_target" "$zt_planet_backup"; then
				logger -t "zerotier" "无法保留原有planet文件"
				exit 1
			fi
			zt_planet_had_original=1
		fi

		if [ -s "$zt_planet_source" ]; then
			# Snapshot the upload once; both the published file and NVRAM
			# payload must describe the same bytes even if the upload changes.
			if ! cp "$zt_planet_source" "$zt_planet_stage" ||
			   [ ! -s "$zt_planet_stage" ]; then
				logger -t "zerotier" "无法暂存上传的planet文件"
				exit 1
			fi
			# The source can be changed and restored while cp is running. Hash
			# the private copy itself so a torn snapshot cannot pass solely
			# because the original pathname has returned to its prior bytes.
			zt_planet_stage_checksum=$(md5sum "$zt_planet_stage") || {
				logger -t "zerotier" "无法校验planet私有快照"
				exit 1
			}
			zt_planet_stage_checksum=${zt_planet_stage_checksum%% *}
			if [ "$zt_planet_stage_checksum" != "$zt_planet_source_snapshot_checksum" ]; then
				logger -t "zerotier" "planet私有快照与上传源初始内容不一致，拒绝发布"
				exit 1
			fi
			# Detect same-inode writes while cp is constructing the private
			# snapshot; a torn or ambiguous copy must never be published.
			if ! zerotier_planet_source_snapshot_is_unchanged; then
				logger -t "zerotier" "上传planet内容在快照复制期间发生变化，拒绝发布"
				exit 1
			fi
			if ! base64 "$zt_planet_stage" > "$zt_planet_encoded" ||
			   [ ! -s "$zt_planet_encoded" ]; then
				logger -t "zerotier" "无法编码暂存的planet文件"
				exit 1
			fi
			if ! zerotier_planet_source_is_unchanged; then
				logger -t "zerotier" "上传planet路径在快照期间发生替换，拒绝发布"
				exit 1
			fi
			if ! chmod 600 "$zt_planet_stage"; then
				logger -t "zerotier" "无法限制planet暂存文件权限"
				exit 1
			fi
			if [ -L "$zt_planet_target" ] ||
			   { [ -e "$zt_planet_target" ] && [ ! -f "$zt_planet_target" ]; }; then
				logger -t "zerotier" "拒绝替换非普通planet目标"
				exit 1
			fi
			zt_planet_delete_pending=1
			if ! mv -fT "$zt_planet_stage" "$zt_planet_target"; then
				logger -t "zerotier" "上传的planet文件发布失败"
				exit 1
			fi
			zt_planet_new_value="$(cat "$zt_planet_encoded")" || exit 1
		else
			if ! zerotier_planet_source_snapshot_is_unchanged; then
				logger -t "zerotier" "空planet上传内容在处理期间发生变化，拒绝清除配置"
				exit 1
			fi
			zt_planet_delete_pending=1
			if ! rm -f "$zt_planet_target"; then
				logger -t "zerotier" "无法删除旧planet文件"
				exit 1
			fi
			zt_planet_new_value=""
		fi

		# Recheck at the transaction boundary. A replaced upload aborts and
		# the EXIT trap restores the last-good planet file.
		if ! zerotier_planet_source_is_unchanged; then
			logger -t "zerotier" "上传planet路径在提交前发生替换，回滚本次导入"
			exit 1
		fi

		# Keep NVRAM and the file in sync; a failed set/commit restores both.
		if ! nvram set zerotier_planet="$zt_planet_new_value" ||
		   ! nvram commit; then
			logger -t "zerotier" "上传的planet配置持久化失败"
			if ! nvram set zerotier_planet="$zt_planet_old_value" ||
			   ! nvram commit; then
				# The flash value is uncertain. Keep the NVRAM snapshot and file
				# recovery link even if the EXIT trap restores the file.
				zt_planet_preserve_backup=1
				logger -t "zerotier" "planet NVRAM值回滚失败；保留私有恢复目录: $zt_planet_import_dir"
			fi
			exit 1
		fi

		zt_planet_transaction_active=0
		# A check followed by rm -f still has a pathname race: a newer upload
		# can replace the leaf between those two operations and be unlinked.
		# Move the candidate into a private directory on the same filesystem,
		# then verify the object that was actually moved before consuming it.
		zt_planet_original_source="$zt_planet_source"
		case "$zt_planet_original_source" in
			*/*)
				zt_planet_source_parent=${zt_planet_original_source%/*}
				[ -n "$zt_planet_source_parent" ] || zt_planet_source_parent=/
				;;
			*) zt_planet_source_parent=. ;;
		esac
		if ! zerotier_planet_source_snapshot_is_unchanged; then
			# A later upload or same-inode update already exists at the source.
			logger -t "zerotier" "planet已导入；上传源在快照后发生变化，保留后续上传: $zt_planet_original_source"
		elif ! zerotier_create_private_stage_dir "$zt_planet_source_parent" planet-consume; then
			logger -t "zerotier" "planet已导入，但无法创建上传消费隔离目录，保留上传: $zt_planet_original_source"
		else
			zt_planet_consume_dir="$ZT_PRIVATE_STAGE_DIR"
			zt_planet_consume_file="$zt_planet_consume_dir/planet.upload"
			if ! mv -fT "$zt_planet_original_source" "$zt_planet_consume_file"; then
				logger -t "zerotier" "planet已导入，但无法原子隔离已消费的上传: $zt_planet_original_source"
				if ! rmdir "$zt_planet_consume_dir"; then
					logger -t "zerotier" "planet上传隔离目录需要人工检查: $zt_planet_consume_dir"
				fi
			else
				zt_planet_source="$zt_planet_consume_file"
				if zerotier_planet_source_snapshot_is_unchanged; then
					if ! zerotier_cleanup_private_stage_file "$zt_planet_consume_file" "$zt_planet_consume_dir"; then
						logger -t "zerotier" "planet已导入，但已消费上传的隔离副本清理失败: $zt_planet_consume_dir"
					fi
				else
					# The source leaf was replaced after the pathname check. Restore
					# the moved object only if no newer upload now owns that name.
					zt_planet_source="$zt_planet_original_source"
					if mv -nT "$zt_planet_consume_file" "$zt_planet_original_source" &&
					   [ ! -e "$zt_planet_consume_file" ] &&
					   [ ! -L "$zt_planet_consume_file" ]; then
						if ! rmdir "$zt_planet_consume_dir"; then
							logger -t "zerotier" "planet上传已恢复，但隔离目录清理失败: $zt_planet_consume_dir"
						fi
					else
						# -nT must never overwrite a newer upload. Keep the moved
						# object in its private directory if the source is occupied.
					logger -t "zerotier" "planet已导入；检测到并发上传，旧上传已保留在隔离目录: $zt_planet_consume_dir"
				fi
				fi
			fi
		fi
		exit 0
	)
}

# Read every startup selector before allowing identity or service side effects.
# Missing keys keep the legacy empty default; backend/read/close errors abort.
zerotier_validate_network_id() {
	[ "$#" -eq 1 ] || return 1
	[ -n "$1" ] || return 0
	case "$1" in
		*[!0123456789abcdefABCDEF]*) return 1 ;;
	esac
	[ "${#1}" -eq 16 ]
}


# Validate and snapshot Moon inputs before start_zero stops an existing daemon.
zerotier_moon_id_is_valid() {
	[ "$#" -eq 1 ] || return 1
	[ -z "$1" ] && return 0
	case "$1" in
		*[!0123456789abcdefABCDEF]*) return 1 ;;
	esac
	[ "${#1}" -eq 10 ]
}

zerotier_preflight_moon_settings() {
	[ "$#" -eq 1 ] || return 1
	zt_moon_preflight_mode="$1"
	zt_moon_create_ip_snapshot=""
	zt_moon_create_old_id_snapshot=""
	zt_moon_remove_old_id_snapshot=""

	case "$zt_moon_preflight_mode" in
		1)
			if ! zt_moon_create_snapshot="$(nvram get_snapshot_checked -- zerotiermoon_ip zerotiermoon_id)"; then
				logger -t "zerotier" "无法原子读取ZeroTier Moon配置快照"
				return 1
			fi
			case "$zt_moon_create_snapshot" in
				*:) 
					logger -t "zerotier" "ZeroTier Moon配置快照字段不完整"
					return 1
					;;
				*:*) ;;
				*)
					logger -t "zerotier" "ZeroTier Moon配置快照字段数量无效"
					return 1
					;;
			esac
			zt_moon_create_snapshot_rest="$zt_moon_create_snapshot"
			zt_moon_create_ip_encoded=${zt_moon_create_snapshot_rest%%:*}
			zt_moon_create_old_id_encoded=${zt_moon_create_snapshot_rest#*:}
			case "$zt_moon_create_ip_encoded:$zt_moon_create_old_id_encoded" in
				:*|*:) 
					logger -t "zerotier" "ZeroTier Moon配置快照包含空编码字段"
					return 1
					;;
				*::*)
					logger -t "zerotier" "ZeroTier Moon配置快照字段数量无效"
					return 1
					;;
			esac
			if ! zerotier_decode_snapshot_field "$zt_moon_create_ip_encoded"; then
				logger -t "zerotier" "ZeroTier Moon地址快照解码失败"
				return 1
			fi
			zt_moon_create_ip_decoded="$ZT_SNAPSHOT_DECODED"
			if ! zerotier_decode_snapshot_field "$zt_moon_create_old_id_encoded"; then
				logger -t "zerotier" "原有ZeroTier Moon身份快照解码失败"
				return 1
			fi
			zt_moon_create_old_id_decoded="$ZT_SNAPSHOT_DECODED"
			# Publish the pair only after both fields have been decoded.
			zt_moon_create_ip_snapshot="$zt_moon_create_ip_decoded"
			zt_moon_create_old_id_snapshot="$zt_moon_create_old_id_decoded"
			if [ -z "$zt_moon_create_ip_snapshot" ]; then
				zt_moon_create_ip_snapshot="$(ifconfig -a ppp0 | grep 'inet addr:' | cut -d: -f2 | awk '{ print $1}')"
			fi
			if ! zerotier_moon_ipv4_is_valid "$zt_moon_create_ip_snapshot"; then
				logger -t "zerotier" "ZeroTier Moon地址不是有效IPv4地址"
				return 1
			fi
			;;
		0)
			if ! zt_moon_remove_old_id_snapshot="$(nvram get_checked zerotiermoon_id)"; then
				logger -t "zerotier" "无法读取ZeroTier Moon身份配置"
				return 1
			fi
			if ! zerotier_moon_id_is_valid "$zt_moon_remove_old_id_snapshot"; then
				logger -t "zerotier" "ZeroTier Moon身份地址无效"
				return 1
			fi
			;;
		*)
			return 1
			;;
	esac
	return 0
}


# A trailing marker keeps command substitution from trimming newline bytes
# that belong to an NVRAM value. The CLI encodes empty fields as a single "-".
ZT_SNAPSHOT_DECODE_SENTINEL=".__ZT_SNAPSHOT_END__."

zerotier_decode_snapshot_field() {
	[ "$#" -eq 1 ] || return 1
	ZT_SNAPSHOT_DECODED=""
	case "$1" in
		-)
			return 0
			;;
		""|*[!ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/=]*)
			return 1
			;;
	esac

	zt_snapshot_decoded_output="$(
		printf '%s' "$1" | base64 -d || exit 1
		printf '%s' "$ZT_SNAPSHOT_DECODE_SENTINEL"
	)" || return 1
	case "$zt_snapshot_decoded_output" in
		*"$ZT_SNAPSHOT_DECODE_SENTINEL")
			ZT_SNAPSHOT_DECODED=${zt_snapshot_decoded_output%"$ZT_SNAPSHOT_DECODE_SENTINEL"}
			;;
		*)
			return 1
			;;
	esac
	return 0
}

zerotier_load_start_settings() {
	if ! zt_start_snapshot="$(nvram get_snapshot_checked -- zerotier_moonid zerotier_secret zerotiermoon_enable zerotier_planet zerotier_id)"; then
		logger -t "zerotier" "无法原子读取启动配置快照"
		return 1
	fi

	# The CLI returns exactly five colon-separated base64 fields. Base64 has
	# no colon, and "-" is reserved for an absent/empty NVRAM key.
	case "$zt_start_snapshot" in
		*:*:*:*:*) ;;
		*)
			logger -t "zerotier" "启动配置快照字段数量无效"
			return 1
			;;
	esac
	zt_start_snapshot_rest="$zt_start_snapshot"
	zt_start_moonid_encoded=${zt_start_snapshot_rest%%:*}
	zt_start_snapshot_rest=${zt_start_snapshot_rest#*:}
	zt_start_secret_encoded=${zt_start_snapshot_rest%%:*}
	zt_start_snapshot_rest=${zt_start_snapshot_rest#*:}
	zt_start_moon_enable_encoded=${zt_start_snapshot_rest%%:*}
	zt_start_snapshot_rest=${zt_start_snapshot_rest#*:}
	zt_start_planet_encoded=${zt_start_snapshot_rest%%:*}
	zt_start_network_id_encoded=${zt_start_snapshot_rest#*:}
	case "$zt_start_network_id_encoded" in
		*:*|"")
			logger -t "zerotier" "启动配置快照字段数量无效"
			return 1
			;;
	esac
	case "$zt_start_moonid_encoded:$zt_start_secret_encoded:$zt_start_moon_enable_encoded:$zt_start_planet_encoded:$zt_start_network_id_encoded" in
		*::*)
			logger -t "zerotier" "启动配置快照包含空编码字段"
			return 1
			;;
	esac

	if ! zerotier_decode_snapshot_field "$zt_start_moonid_encoded"; then
		logger -t "zerotier" "启动配置快照中的Moon身份解码失败"
		return 1
	fi
	zt_start_moonid="$ZT_SNAPSHOT_DECODED"
	if ! zerotier_decode_snapshot_field "$zt_start_secret_encoded"; then
		logger -t "zerotier" "启动配置快照中的身份密钥解码失败"
		return 1
	fi
	zt_start_secret="$ZT_SNAPSHOT_DECODED"
	if ! zerotier_decode_snapshot_field "$zt_start_moon_enable_encoded"; then
		logger -t "zerotier" "启动配置快照中的Moon开关解码失败"
		return 1
	fi
	zt_start_moon_enable="$ZT_SNAPSHOT_DECODED"
	if ! zerotier_decode_snapshot_field "$zt_start_planet_encoded"; then
		logger -t "zerotier" "启动配置快照中的planet解码失败"
		return 1
	fi
	zt_start_planet="$ZT_SNAPSHOT_DECODED"
	if ! zerotier_decode_snapshot_field "$zt_start_network_id_encoded"; then
		logger -t "zerotier" "启动配置快照中的网络ID解码失败"
		return 1
	fi
	zt_start_network_id="$ZT_SNAPSHOT_DECODED"

	# Reject invalid selectors before publishing the snapshot or stopping
	# an already-running daemon. Only the UI's explicit Moon values are valid.
	case "$zt_start_moon_enable" in
		""|0|1) ;;
		*)
			logger -t "zerotier" "ZeroTier Moon启用配置无效"
			return 1
			;;
	esac
	if ! zerotier_validate_network_id "$zt_start_network_id"; then
		logger -t "zerotier" "ZeroTier网络ID必须为空或16位十六进制"
		return 1
	fi

	# Publish only after the complete transaction snapshot is decoded/validated.
	moonid="$zt_start_moonid"
	secret="$zt_start_secret"
	enablemoonserv="$zt_start_moon_enable"
	planet="$zt_start_planet"
	zt_network_id="$zt_start_network_id"
	return 0
}

start_instance() {
	cfg="$1"
	echo $cfg
	port=""
	args=""
	
	if ! zerotier_prepare_config_directory; then
		logger -t "zerotier" "无法安全准备ZeroTier配置目录"
		return 1
	fi
	if ! zerotier_prepare_identity; then
		logger -t "zerotier" "ZeroTier身份文件准备失败"
		return 1
	fi
	if [ -n "$port" ]; then
		args="$args -p$port"
	fi

	
	if [ -L "$PLANET" ] ||
	   { [ -e "$PLANET" ] && [ ! -f "$PLANET" ]; }; then
		logger -t "zerotier" "上传的planet路径不是安全普通文件"
		return 1
	fi
	if [ -f "$PLANET" ]; then
		logger -t "zerotier" "检测到上传的planet文件，正在安全导入..."
		if ! zerotier_import_planet_file "$PLANET"; then
			logger -t "zerotier" "上传的planet导入失败，取消本次启动"
			return 1
		fi
	elif [ -n "$planet" ]; then
		logger -t "zerotier" "找到NVRAM planet,正在安全写入文件,请稍后..."
		if ! zerotier_publish_planet_base64 "$planet"; then
			logger -t "zerotier" "planet文件写入失败，取消本次启动"
			return 1
		fi
	fi

	if [ -n "$enablemoonserv" ]; then
		if [ "$enablemoonserv" -eq "1" ]; then
			logger -t "zerotier" "creat moon start"
			if ! creat_moon; then
				logger -t "zerotier" "ZeroTier Moon创建失败"
				return 1
			fi
		else
			logger -t "zerotier" "remove moon start"
			if ! remove_moon; then
				logger -t "zerotier" "ZeroTier Moon清理失败"
				return 1
			fi
		fi
	fi

	if ! add_join "$zt_network_id"; then
		logger -t "zerotier" "无效的ZeroTier网络ID或无法创建加入文件"
		return 1
	fi

	# Do not let the daemon inherit FD 9 and retain the lifecycle lock.
	$PROG $args $config_path 9>&- >/dev/null 2>&1 &

	if ! rules; then
		logger -t "zerotier" "ZeroTier接口/路由未在限定时间内就绪，停止本次启动"
		if ! kill_z; then
			logger -t "zerotier" "启动失败后仍无法确认ZeroTier进程退出"
		fi
		return 1
	fi

	if [ -n "$moonid" ]; then
		if "$PROGCLI" -D"$config_path" orbit "$moonid" "$moonid"; then
			logger -t "zerotier" "orbit moonid $moonid ok!"
		else
			zt_orbit_status=$?
			logger -t "zerotier" "ZeroTier Moon orbit失败 (status=$zt_orbit_status)"
			if ! zerotier_rollback_failed_start; then
				logger -t "zerotier" "Moon orbit失败后网络清理未完成，保留恢复状态"
			fi
			return 1
		fi
	fi


}

zerotier_rollback_failed_start() {
	# The daemon must be confirmed stopped before removing its published network state.
	if ! kill_z; then
		logger -t "zerotier" "Moon orbit失败后无法确认ZeroTier进程退出"
		return 1
	fi

	zt_start_rollback_status=0
	if ! del_rules; then
		logger -t "zerotier" "Moon orbit失败后防火墙规则清理未完成"
		zt_start_rollback_status=1
	fi
	if ! zero_route "del"; then
		logger -t "zerotier" "Moon orbit失败后静态路由清理未完成"
		zt_start_rollback_status=1
	fi
	if [ "$zt_start_rollback_status" -eq 0 ] &&
	   ! zerotier_firewall_state_clear; then
		logger -t "zerotier" "Moon orbit失败后无法清除网络恢复检查点"
		zt_start_rollback_status=1
	fi
	return "$zt_start_rollback_status"
}

add_join() {
	zt_network_id="$1"
	[ -n "$zt_network_id" ] || return 0
	if ! zerotier_validate_network_id "$zt_network_id"; then
		logger -t "zerotier" "ZeroTier网络ID必须为16位十六进制"
		return 1
	fi
	zt_network_dir="$config_path/networks.d"
	if [ ! -d "$zt_network_dir" ] || [ -L "$zt_network_dir" ]; then
		logger -t "zerotier" "ZeroTier networks.d目录不可用"
		return 1
	fi
	zt_network_file="$zt_network_dir/$zt_network_id.conf"
	if [ -L "$zt_network_file" ] ||
	   { [ -e "$zt_network_file" ] && [ ! -f "$zt_network_file" ]; }; then
		logger -t "zerotier" "拒绝跟随非普通ZeroTier加入文件"
		return 1
	fi
	if ! touch "$zt_network_file" || ! chmod 600 "$zt_network_file"; then
		logger -t "zerotier" "无法创建/保护ZeroTier加入文件"
		return 1
	fi
	return 0
}


zerotier_interface_name() {
	ifconfig | awk '$1 ~ /^zt/ { sub(/:$/, "", $1); print $1; exit }'
}

zerotier_kernel_route_segment() {
	[ -n "$1" ] || return 1
	# A failed route dump is UNKNOWN, not an empty table. Capture the command
	# status before parsing so the POSIX shell pipeline cannot hide it.
	zt_kernel_routes="$(ip route)" || return 1
	printf '%s\n' "$zt_kernel_routes" | awk -v zt_if="$1" '
	{
		dev = ""
		proto = ""
		for (i = 1; i < NF; i++) {
			if ($i == "dev")
				dev = $(i + 1)
			else if ($i == "proto")
				proto = $(i + 1)
		}
		if (dev == zt_if && proto == "kernel") {
			print $1
			exit
		}
	}'
}

zerotier_wait_interface() {
	zerotier_wait=0
	while :; do
		zt0="$(zerotier_interface_name)"
		if [ -n "$zt0" ]; then
			printf '%s\n' "$zt0"
			return 0
		fi
		if [ "$zerotier_wait" -ge "$ZT_READY_TIMEOUT" ]; then
			break
		fi
		sleep 1
		zerotier_wait=$((zerotier_wait + 1))
	done
	return 1
}

zerotier_wait_route() {
	zerotier_wait=0
	while :; do
		ip_segment="$(zerotier_kernel_route_segment "$1")"
		if [ -n "$ip_segment" ]; then
			printf '%s\n' "$ip_segment"
			return 0
		fi
		if [ "$zerotier_wait" -ge "$ZT_READY_TIMEOUT" ]; then
			break
		fi
		sleep 1
		zerotier_wait=$((zerotier_wait + 1))
	done
	return 1
}

# Keep the table selector before the iptables operation. iptables accepts
# "-t nat -C CHAIN ..."; placing -t after -C is not parsed as the nat table.
zerotier_firewall_rule_action() {
	[ "$#" -ge 2 ] || return 2
	zerotier_firewall_action="$1"
	zerotier_firewall_action_table="$2"
	shift 2
	case "$zerotier_firewall_action" in
		-C|-D) ;;
		*) return 2 ;;
	esac
	if [ -n "$zerotier_firewall_action_table" ]; then
		iptables -t "$zerotier_firewall_action_table" "$zerotier_firewall_action" "$@"
	else
		iptables "$zerotier_firewall_action" "$@"
	fi
}

# iptables 1.8.7 supports -C. Treat only exit status 1 as "absent";
# command/xtables failures must not be mistaken for completed cleanup.
ZEROTIER_RULE_DELETE_LIMIT=32
zerotier_delete_firewall_rule() {
	zerotier_rule_table=""
	if [ "${1:-}" = "-t" ]; then
		[ "$#" -ge 4 ] || return 1
		zerotier_rule_table="$2"
		case "$zerotier_rule_table" in
			filter|nat|mangle|raw|security) ;;
			*) return 1 ;;
		esac
		shift 2
	fi
	[ "$#" -ge 1 ] || return 1

	zerotier_rule_delete_count=0
	while [ "$zerotier_rule_delete_count" -lt "$ZEROTIER_RULE_DELETE_LIMIT" ]; do
		if zerotier_firewall_rule_action -C "$zerotier_rule_table" "$@" >/dev/null 2>&1; then
			if ! zerotier_firewall_rule_action -D "$zerotier_rule_table" "$@" >/dev/null 2>&1; then
				logger -t "zerotier" "防火墙规则删除失败: iptables -D $*"
				return 1
			fi
			zerotier_rule_delete_count=$((zerotier_rule_delete_count + 1))
		else
			zerotier_rule_check_status=$?
			case "$zerotier_rule_check_status" in
				1) return 0 ;;
				*)
					logger -t "zerotier" "防火墙规则状态检查失败: iptables -C $* (status=$zerotier_rule_check_status)"
					return 1
					;;
			esac
		fi
	done

	# Bound duplicate cleanup. Refuse to claim success if more copies remain.
	if zerotier_firewall_rule_action -C "$zerotier_rule_table" "$@" >/dev/null 2>&1; then
		logger -t "zerotier" "防火墙规则重复数量超过清理上限: $*"
		return 1
	else
		zerotier_rule_check_status=$?
		[ "$zerotier_rule_check_status" -eq 1 ] && return 0
		logger -t "zerotier" "防火墙规则最终状态检查失败: $* (status=$zerotier_rule_check_status)"
		return 1
	fi
}

# Validate the exact route tuple before persisting or replaying it.
# iproute2 may print a host route without /32, which iptables treats as /32.
zerotier_ipv4_cidr_is_valid() {
	[ "$#" -eq 1 ] || return 1
	printf '%s\n' "$1" | awk -F/ '
		END {
			if (NR != 1 || (NF != 1 && NF != 2) ||
			    $1 == "" || $1 !~ /^[0-9.]+$/)
				exit 1
			octet_count = split($1, octets, "[.]")
			if (octet_count != 4)
				exit 1
			for (i = 1; i <= 4; ++i) {
				if (octets[i] !~ /^[0-9]+$/ ||
				    length(octets[i]) > 3 ||
				    (length(octets[i]) > 1 && substr(octets[i], 1, 1) == "0") ||
				    octets[i] + 0 > 255)
					exit 1
			}
			prefix = 32
			if (NF == 2) {
				if ($2 !~ /^[0-9]+$/ ||
				    (length($2) > 1 && substr($2, 1, 1) == "0") ||
				    $2 + 0 > 32)
					exit 1
				prefix = $2 + 0
			}
			# Linux IPv4 routes require a canonical network prefix: host bits
			# set in a destination fail with EINVAL rather than being masked.
			remaining = prefix
			for (i = 1; i <= 4; ++i) {
				if (remaining >= 8) {
					remaining -= 8
					continue
				}
				if (remaining == 0) {
					if (octets[i] + 0 != 0)
						exit 1
				} else {
					block = 1
					for (j = remaining; j < 8; ++j)
						block *= 2
					if ((octets[i] + 0) % block != 0)
						exit 1
				}
				remaining = 0
			}
			exit 0
		}
	'
}

# ZeroTier static routes accept only an IPv4 destination (optionally with a
# prefix) and a bare IPv4 next hop. Never pass iproute2 keywords or extra
# tokens from persistent NVRAM directly to route add/show/delete.
zerotier_static_route_tuple_is_valid() {
	[ "$#" -eq 2 ] || return 1
	zerotier_ipv4_cidr_is_valid "$1" || return 1
	[ "${2#*/}" = "$2" ] || return 1
	zerotier_ipv4_cidr_is_valid "$2"
}

zerotier_firewall_state_save() {
	[ -n "$zt0" ] && [ -d "$config_path" ] && [ ! -L "$config_path" ] || return 1
	case "$zt0" in
		zt*) ;;
		*) return 1 ;;
	esac
	case "$zt0" in
		*[!A-Za-z0-9_.:-]*) return 1 ;;
	esac
	if [ -n "$ip_segment" ] && ! zerotier_ipv4_cidr_is_valid "$ip_segment"; then
		return 1
	fi

	zt_state_file="$config_path/.firewall-state"
	if [ -e "$zt_state_file" ] || [ -L "$zt_state_file" ]; then
		[ -f "$zt_state_file" ] && [ ! -L "$zt_state_file" ] || return 1
	fi
	zerotier_create_private_stage_dir "$config_path" firewall-state || return 1
	zt_state_stage_dir="$ZT_PRIVATE_STAGE_DIR"
	zt_state_tmp="$zt_state_stage_dir/state"
	if ! printf '%s\n%s\n' "$zt0" "$ip_segment" > "$zt_state_tmp"; then
		zerotier_cleanup_private_stage_file "$zt_state_tmp" "$zt_state_stage_dir" || logger -t "zerotier" "无法清理防火墙状态暂存目录"
		return 1
	fi
	if ! chmod 600 "$zt_state_tmp" || ! mv -fT "$zt_state_tmp" "$zt_state_file"; then
		zerotier_cleanup_private_stage_file "$zt_state_tmp" "$zt_state_stage_dir" || logger -t "zerotier" "无法清理防火墙状态暂存目录"
		return 1
	fi
	if ! zerotier_cleanup_private_stage_file "$zt_state_tmp" "$zt_state_stage_dir"; then
		logger -t "zerotier" "防火墙状态已发布，但暂存目录清理失败"
		return 1
	fi
	zt_firewall_state_checkpoint_loaded=1
	return 0
}

zerotier_firewall_state_load() {
	zt_firewall_state_checkpoint_loaded=0
	[ -d "$config_path" ] && [ ! -L "$config_path" ] || return 1
	zt_state_file="$config_path/.firewall-state"
	[ -f "$zt_state_file" ] && [ ! -L "$zt_state_file" ] || return 1
	{
		IFS= read -r zt_state_saved_interface || return 1
		IFS= read -r zt_state_saved_segment || return 1
		zt_state_extra=""
		if IFS= read -r zt_state_extra; then
			return 1
		fi
		# read returns failure both for clean EOF and for an unterminated
		# trailing fragment. Only an empty value is a clean end of file.
		[ -z "$zt_state_extra" ] || return 1
	} < "$zt_state_file"
	case "$zt_state_saved_interface" in
		zt*) ;;
		*) return 1 ;;
	esac
	case "$zt_state_saved_interface" in
		*[!A-Za-z0-9_.:-]*) return 1 ;;
	esac
	if [ -n "$zt_state_saved_segment" ] &&
	   ! zerotier_ipv4_cidr_is_valid "$zt_state_saved_segment"; then
		return 1
	fi

	zt_firewall_state_checkpoint_loaded=1
	return 0
}

# Clear only a regular, non-symlink checkpoint after cleanup has been verified.

# Recover only a validated, complete two-line prefix during explicit stop.
# The first two LF-terminated fields identify the rules we installed; a
# trailing complete record is discarded only after the tuple is validated.
# Startup replay and firewall deletion remain strict and never call this helper.
zerotier_firewall_state_recover_prefix() {
	zt_firewall_state_checkpoint_loaded=0
	[ -d "$config_path" ] && [ ! -L "$config_path" ] || return 1
	zt_state_file="$config_path/.firewall-state"
	[ -f "$zt_state_file" ] && [ ! -L "$zt_state_file" ] || return 1
	{
		IFS= read -r zt_state_saved_interface || return 1
		IFS= read -r zt_state_saved_segment || return 1
		# Require a complete extra record: a short base tuple or an
		# unterminated first extra record remains fail-closed.
		IFS= read -r zt_state_extra || return 1
	} < "$zt_state_file" || return 1
	case "$zt_state_saved_interface" in
		zt*) ;;
		*) return 1 ;;
	esac
	case "$zt_state_saved_interface" in
		*[!A-Za-z0-9_.:-]*) return 1 ;;
	esac
	if [ -n "$zt_state_saved_segment" ] &&
	   ! zerotier_ipv4_cidr_is_valid "$zt_state_saved_segment"; then
		return 1
	fi

	# A damaged checkpoint is recoverable only after the live kernel route
	# is positively confirmed absent. A different live route can identify a
	# separate, older source-NAT rule that this prefix cannot account for.
	zt_recovery_routes="$(ip route)" || return 1
	zt_recovery_route_found="$(printf '%s\n' "$zt_recovery_routes" | awk -v zt_if="$zt_state_saved_interface" '
		{
			for (i = 1; i < NF; i++) {
				if ($i == "dev" && $(i + 1) == zt_if)
					found = 1
			}
		}
		END { print found ? 1 : 0 }
	')" || return 1
	[ "$zt_recovery_route_found" = "0" ] || return 1
	zt_firewall_state_checkpoint_loaded=1
	return 0
}

zerotier_firewall_state_clear() {
	[ -d "$config_path" ] && [ ! -L "$config_path" ] || return 1
	zt_state_file="$config_path/.firewall-state"
	if [ -e "$zt_state_file" ] || [ -L "$zt_state_file" ]; then
		[ -f "$zt_state_file" ] && [ ! -L "$zt_state_file" ] || return 1
		rm -f "$zt_state_file" || return 1
	fi
	zt_firewall_state_checkpoint_loaded=0
	return 0
}

# Replay the old interface/segment before a replacement daemon may publish
# any new network state. Failed cleanup leaves the checkpoint for the next try.
zerotier_replay_firewall_state() {
	zt_state_file="$config_path/.firewall-state"
	zt_route_state_file="$config_path/.static-routes-state"
	zt_firewall_state_present=0
	zt_route_state_present=0
	if [ -e "$zt_state_file" ] || [ -L "$zt_state_file" ]; then
		zt_firewall_state_present=1
	fi
	if [ -e "$zt_route_state_file" ] || [ -L "$zt_route_state_file" ]; then
		zt_route_state_present=1
		if ! zerotier_static_route_state_load; then
			logger -t "zerotier" "ZeroTier静态路由恢复清单无效，拒绝启动替代守护进程"
			return 1
		fi
	fi
	if [ "$zt_firewall_state_present" = 0 ] && [ "$zt_route_state_present" = 0 ]; then
		return 0
	fi
	if [ "$zt_firewall_state_present" = 1 ]; then
		if ! zerotier_firewall_state_load; then
			logger -t "zerotier" "防火墙清理状态无效，拒绝启动替代守护进程"
			return 1
		fi
		zt0="$zt_state_saved_interface"
		ip_segment="$zt_state_saved_segment"
		if [ "$zt_route_state_present" = 1 ] &&
		   [ "$zt_route_saved_interface" != "$zt0" ]; then
			logger -t "zerotier" "防火墙与静态路由恢复清单接口不一致"
			return 1
		fi
		if ! del_rules; then
			logger -t "zerotier" "旧ZeroTier防火墙规则清理失败，保留恢复状态"
			return 1
		fi
	elif [ "$zt_route_state_present" = 1 ]; then
		zt0="$zt_route_saved_interface"
	fi
	# A route manifest captures exactly what was installed. Legacy installs
	# without one retain the previous checked-NVRAM fallback.
	if ! zero_route "del"; then
		logger -t "zerotier" "旧ZeroTier静态路由清理失败，保留恢复状态"
		return 1
	fi
	if [ "$zt_firewall_state_present" = 1 ] &&
	   ! zerotier_firewall_state_clear; then
		logger -t "zerotier" "旧ZeroTier清理状态无法移除，拒绝启动替代守护进程"
		return 1
	fi
	zt0=""
	ip_segment=""
	return 0
}

zerotier_add_firewall_rule() {
	if iptables "$@"; then
		return 0
	fi

	logger -t "zerotier" "防火墙规则安装失败: iptables $*"
	# Remove every rule from this transaction; the rejected append may follow
	# one or more successful appends, so cleanup must cover the whole set.
	if ! del_rules; then
		logger -t "zerotier" "防火墙规则安装失败后回滚不完整"
	elif ! zerotier_firewall_state_clear; then
		logger -t "zerotier" "防火墙规则回滚后恢复状态无法移除"
	fi
	return 1
}


zerotier_read_nat_enabled() {
	if ! nat_enable="$(nvram get_checked zerotier_nat)"; then
		logger -t "zerotier" "无法读取ZeroTier NAT配置"
		return 1
	fi
	case "$nat_enable" in
		""|0) nat_enable=0 ;;
		1) ;;
		*)
			logger -t "zerotier" "无效的ZeroTier NAT配置"
			return 1
			;;
	esac
	return 0
}

zerotier_validate_static_route_count() {
	zt_route_count="$1"
	case "$zt_route_count" in
		"") zt_route_count=0 ;;
		*[!0-9]*)
			return 1
			;;
	esac
	# Remove the full leading-zero run in one expansion. A per-character
	# loop makes corrupted, heavily padded NVRAM values quadratic to process.
	zt_route_count=${zt_route_count#"${zt_route_count%%[!0]*}"}
	[ -n "$zt_route_count" ] || zt_route_count=0
	[ "${#zt_route_count}" -le 2 ] || return 1
	[ "$zt_route_count" -le "$ZT_MAX_STATIC_ROUTES" ] 2>/dev/null
}


zerotier_static_route_read_snapshot() {
	[ "$#" -eq 1 ] || return 1
	zt_static_route_index="$1"
	case "$zt_static_route_index" in ""|*[!0-9]*) return 1 ;; esac
	[ "${#zt_static_route_index}" -le 2 ] || return 1
	[ "$zt_static_route_index" -lt "$ZT_MAX_STATIC_ROUTES" ] 2>/dev/null || return 1

	zt_static_route_enable_snapshot=""
	zt_static_route_ip_snapshot=""
	zt_static_route_gateway_snapshot=""
	zt_static_route_snapshot=""
	if ! zt_static_route_snapshot="$(nvram get_snapshot_checked -- \
		"zero_enable_x$zt_static_route_index" \
		"zero_ip_x$zt_static_route_index" \
		"zero_route_x$zt_static_route_index")"; then
		return 1
	fi

	case "$zt_static_route_snapshot" in *:*:*) ;; *) return 1 ;; esac
	zt_static_route_snapshot_rest="$zt_static_route_snapshot"
	zt_static_route_enable_encoded=${zt_static_route_snapshot_rest%%:*}
	zt_static_route_snapshot_rest=${zt_static_route_snapshot_rest#*:}
	zt_static_route_ip_encoded=${zt_static_route_snapshot_rest%%:*}
	zt_static_route_gateway_encoded=${zt_static_route_snapshot_rest#*:}
	case "$zt_static_route_gateway_encoded" in *:*) return 1 ;; esac
	case "$zt_static_route_enable_encoded:$zt_static_route_ip_encoded:$zt_static_route_gateway_encoded" in
		:*|*:|*::*) return 1 ;;
	esac

	if ! zerotier_decode_snapshot_field "$zt_static_route_enable_encoded"; then return 1; fi
	zt_static_route_enable_decoded="$ZT_SNAPSHOT_DECODED"
	if ! zerotier_decode_snapshot_field "$zt_static_route_ip_encoded"; then return 1; fi
	zt_static_route_ip_decoded="$ZT_SNAPSHOT_DECODED"
	if ! zerotier_decode_snapshot_field "$zt_static_route_gateway_encoded"; then return 1; fi
	zt_static_route_gateway_decoded="$ZT_SNAPSHOT_DECODED"

	zt_static_route_enable_snapshot="$zt_static_route_enable_decoded"
	zt_static_route_ip_snapshot="$zt_static_route_ip_decoded"
	zt_static_route_gateway_snapshot="$zt_static_route_gateway_decoded"
	return 0
}


zerotier_preflight_static_routes() {
	if ! zt_preflight_route_count="$(nvram get_checked zero_staticnum_x)"; then
		logger -t "zerotier" "无法读取静态路由数量配置"
		return 1
	fi
	if ! zerotier_validate_static_route_count "$zt_preflight_route_count"; then
		logger -t "zerotier" "静态路由数量配置超出允许范围 (0-$ZT_MAX_STATIC_ROUTES)"
		return 1
	fi
	[ "$zt_route_count" -gt 0 ] || return 0
	# A single destination must have one managed next hop. Multiple rows for
	# the same prefix can form an ECMP alias that Linux 4.4 cannot safely
	# delete one leg at a time; reject it before stopping the current daemon.
	zt_preflight_seen_destinations=" "
	for zt_preflight_i in $(seq 1 "$zt_route_count"); do
		zt_preflight_j=$((zt_preflight_i - 1))
		if ! zerotier_static_route_read_snapshot "$zt_preflight_j"; then
			logger -t "zerotier" "无法读取静态路由原子配置快照: $zt_preflight_j"
			return 1
		fi
		zt_preflight_enable="$zt_static_route_enable_snapshot"
		zt_preflight_ip="$zt_static_route_ip_snapshot"
		zt_preflight_gateway="$zt_static_route_gateway_snapshot"
		case "$zt_preflight_enable" in
			""|0) continue ;;
			1) ;;
			*)
				logger -t "zerotier" "静态路由启用标志无效: $zt_preflight_j"
				return 1
				;;
		esac
		if [ -z "$zt_preflight_ip" ] || [ -z "$zt_preflight_gateway" ]; then
			logger -t "zerotier" "静态路由配置不完整: $zt_preflight_j"
			return 1
		fi
		if ! zerotier_static_route_tuple_is_valid "$zt_preflight_ip" "$zt_preflight_gateway"; then
			logger -t "zerotier" "静态路由IP或网关不是有效的IPv4地址: $zt_preflight_j"
			return 1
		fi
		# Treat an unqualified host route and its explicit /32 form as the
		# same destination, matching the kernel route representation.
		zt_preflight_destination_key="$zt_preflight_ip"
		if [ "$zt_preflight_destination_key" = "${zt_preflight_destination_key#*/}" ]; then
			zt_preflight_destination_key="$zt_preflight_destination_key/32"
		fi
		case "$zt_preflight_seen_destinations" in
			*" $zt_preflight_destination_key "*)
				logger -t "zerotier" "静态路由目标重复，拒绝创建不受支持的多下一跳路由: $zt_preflight_ip"
				return 1
				;;
		esac
		zt_preflight_seen_destinations="$zt_preflight_seen_destinations$zt_preflight_destination_key "
	done
	return 0
}


# Persist the exact static-route tuples before installing any of them. The
# snapshot is independent of mutable NVRAM settings and survives daemon exit.
zerotier_static_route_state_load() {
	[ -d "$config_path" ] && [ ! -L "$config_path" ] || return 1
	zt_route_state_file="$config_path/.static-routes-state"
	[ -f "$zt_route_state_file" ] && [ ! -L "$zt_route_state_file" ] || return 1
	{
		IFS= read -r zt_route_saved_interface || return 1
		case "$zt_route_saved_interface" in
			zt*) ;;
			*) return 1 ;;
		esac
		case "$zt_route_saved_interface" in
			*[!A-Za-z0-9_.:-]*) return 1 ;;
		esac
		if [ -n "$zt0" ] && [ "$zt0" != "$zt_route_saved_interface" ]; then
			return 1
		fi
		zt_route_saved_count=0
		while :; do
			zt_route_line=""
			if IFS= read -r zt_route_line; then
				:
			else
				# A non-empty final fragment is an incomplete manifest record.
				[ -z "$zt_route_line" ] || return 1
				break
			fi
			case "$zt_route_line" in
				"P "*) zt_route_record_state=P; zt_route_tuple="${zt_route_line#P }" ;;
				"A "*) zt_route_record_state=A; zt_route_tuple="${zt_route_line#A }" ;;
				*) zt_route_record_state=A; zt_route_tuple="$zt_route_line" ;;
			esac
			case "$zt_route_tuple" in
				*" "*) ;;
				*) return 1 ;;
			esac
			zt_route_saved_ip="${zt_route_tuple%% *}"
			zt_route_saved_gateway="${zt_route_tuple#* }"
			case "$zt_route_saved_gateway" in
				""|*" "*) return 1 ;;
			esac
			[ "$zt_route_tuple" = "$zt_route_saved_ip $zt_route_saved_gateway" ] || return 1
			zerotier_static_route_tuple_is_valid "$zt_route_saved_ip" "$zt_route_saved_gateway" || return 1
			zt_route_saved_count=$((zt_route_saved_count + 1))
			[ "$zt_route_saved_count" -le "$ZT_MAX_STATIC_ROUTES" ] || return 1
		done
	} < "$zt_route_state_file"
	zt_route_state_loaded=1
	return 0
}

# Check cleanup feasibility before stopping an otherwise healthy daemon.
# Pending entries are not owned; an exact match or any ambiguous route state
# must leave the running service untouched until the route is independently gone.
zerotier_static_route_state_preflight_cleanup() {
	zt_route_state_file="$config_path/.static-routes-state"
	if [ ! -e "$zt_route_state_file" ] && [ ! -L "$zt_route_state_file" ]; then
		return 0
	fi
	[ -f "$zt_route_state_file" ] && [ ! -L "$zt_route_state_file" ] || return 1
	zerotier_static_route_state_load || return 1
	zt_route_preflight_index=0
	while IFS= read -r zt_route_line; do
		zt_route_preflight_index=$((zt_route_preflight_index + 1))
		[ "$zt_route_preflight_index" -eq 1 ] && continue
		case "$zt_route_line" in
			"P "*) zt_route_record_state=P; zt_route_tuple="${zt_route_line#P }" ;;
			"A "*) zt_route_record_state=A; zt_route_tuple="${zt_route_line#A }" ;;
			*) zt_route_record_state=A; zt_route_tuple="$zt_route_line" ;;
		esac
		zt_route_preflight_ip="${zt_route_tuple%% *}"
		zt_route_preflight_gateway="${zt_route_tuple#* }"
		if ! zt_route_preflight_output="$(ip route show "$zt_route_preflight_ip" 2>/dev/null)"; then
			logger -t "zerotier" "无法在停止服务前检查静态路由: $zt_route_preflight_ip"
			return 1
		fi
		if printf '%s\n' "$zt_route_preflight_output" | zero_route_entry_matches \
		   "$zt_route_preflight_ip" "$zt_route_preflight_gateway" "$zt_route_saved_interface"; then
			if [ "$zt_route_record_state" = P ]; then
				logger -t "zerotier" "待确认静态路由仍然存在，保留当前ZeroTier服务: $zt_route_preflight_ip"
				return 1
			fi
		else
			zt_route_preflight_status=$?
			if [ "$zt_route_preflight_status" -ne 1 ]; then
				logger -t "zerotier" "静态路由状态冲突或未知，保留当前ZeroTier服务: $zt_route_preflight_ip"
				return 1
			fi
		fi
	done < "$zt_route_state_file"
	return 0
}

zerotier_static_route_state_save() {
	zt_route_snapshot_mode="$1"
	case "$zt_route_snapshot_mode" in
		add|cleanup) ;;
		*) return 1 ;;
	esac
	[ -d "$config_path" ] && [ ! -L "$config_path" ] || return 1
	case "$zt0" in
		zt*) ;;
		*) return 1 ;;
	esac
	case "$zt0" in
		*[!A-Za-z0-9_.:-]*) return 1 ;;
	esac
	zt_route_state_file="$config_path/.static-routes-state"
	if [ -e "$zt_route_state_file" ] || [ -L "$zt_route_state_file" ]; then
		# A previous snapshot must be replayed, never silently overwritten.
		return 1
	fi
	zerotier_create_private_stage_dir "$config_path" static-routes || return 1
	zt_route_state_stage_dir="$ZT_PRIVATE_STAGE_DIR"
	zt_route_state_tmp="$zt_route_state_stage_dir/state"
	if ! printf '%s\n' "$zt0" > "$zt_route_state_tmp"; then
		zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir" || logger -t "zerotier" "无法清理静态路由暂存目录"
		return 1
	fi
	if ! zt_preflight_route_count="$(nvram get_checked zero_staticnum_x)" ||
	   ! zerotier_validate_static_route_count "$zt_preflight_route_count"; then
		zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir" || logger -t "zerotier" "无法清理静态路由暂存目录"
		return 1
	fi
	if [ "$zt_route_count" -gt 0 ]; then
		for zt_route_i in $(seq 1 "$zt_route_count"); do
			zt_route_j=$((zt_route_i - 1))
			if ! zerotier_static_route_read_snapshot "$zt_route_j"; then
				zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir" || logger -t "zerotier" "无法清理静态路由暂存目录"
				logger -t "zerotier" "无法读取静态路由原子配置快照: $zt_route_j"
				return 1
			fi
			zt_route_enable="$zt_static_route_enable_snapshot"
			zt_route_ip="$zt_static_route_ip_snapshot"
			zt_route_gateway="$zt_static_route_gateway_snapshot"
			case "$zt_route_enable" in
				""|0) continue ;;
				1) ;;
				*)
					zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir" || logger -t "zerotier" "无法清理静态路由暂存目录"
					return 1
					;;
			esac
			if [ -z "$zt_route_ip" ] || [ -z "$zt_route_gateway" ] ||
			   ! zerotier_static_route_tuple_is_valid "$zt_route_ip" "$zt_route_gateway"; then
				zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir" || logger -t "zerotier" "无法清理静态路由暂存目录"
				return 1
			fi
			zt_route_record_state=A
			if [ "$zt_route_snapshot_mode" = "add" ]; then
				if ! zt_route_existing="$(ip route show "$zt_route_ip" 2>/dev/null)"; then
					zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir" || logger -t "zerotier" "无法清理静态路由暂存目录"
					logger -t "zerotier" "无法检查待安装静态路由: $zt_route_ip"
					return 1
				fi
				if printf '%s\n' "$zt_route_existing" | zero_route_entry_matches "$zt_route_ip" "$zt_route_gateway" "$zt0"; then
					# An exact route predating this start must remain externally owned.
					continue
				else
					zt_route_existing_status=$?
					if [ "$zt_route_existing_status" -ne 1 ]; then
						zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir" || logger -t "zerotier" "无法清理静态路由暂存目录"
						logger -t "zerotier" "待安装静态路由与现有路由冲突: $zt_route_ip"
						return 1
					fi
				fi
				zt_route_record_state=P
				# Reject duplicate selectors before any kernel mutation.
				if grep -Fqx "P $zt_route_ip $zt_route_gateway" "$zt_route_state_tmp"; then
					zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir" || logger -t "zerotier" "无法清理静态路由暂存目录"
					logger -t "zerotier" "静态路由配置包含重复条目: $zt_route_ip"
					return 1
				fi
			fi
			if ! printf '%s %s %s\n' "$zt_route_record_state" "$zt_route_ip" "$zt_route_gateway" >> "$zt_route_state_tmp"; then
				zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir" || logger -t "zerotier" "无法清理静态路由暂存目录"
				return 1
			fi
		done
	fi
	if ! chmod 600 "$zt_route_state_tmp" ||
	   ! mv -fT "$zt_route_state_tmp" "$zt_route_state_file"; then
		zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir" || logger -t "zerotier" "无法清理静态路由暂存目录"
		return 1
	fi
	if ! zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir"; then
		logger -t "zerotier" "静态路由状态已发布，但暂存目录清理失败"
		return 1
	fi
	if ! zerotier_static_route_state_load; then
		logger -t "zerotier" "新建的静态路由恢复清单校验失败"
		return 1
	fi
	return 0
}

# Promote a pending tuple only after "ip route add" succeeds.
# A failed promotion remains pending and cannot authorize route deletion.
zerotier_static_route_state_mark_owned() {
	[ "$#" -eq 2 ] || return 1
	zerotier_static_route_tuple_is_valid "$1" "$2" || return 1
	[ -d "$config_path" ] && [ ! -L "$config_path" ] || return 1
	zt_route_state_file="$config_path/.static-routes-state"
	[ -f "$zt_route_state_file" ] && [ ! -L "$zt_route_state_file" ] || return 1
	zerotier_create_private_stage_dir "$config_path" static-routes || return 1
	zt_route_state_stage_dir="$ZT_PRIVATE_STAGE_DIR"
	zt_route_state_tmp="$zt_route_state_stage_dir/state"
	if ! awk -v route_ip="$1" -v route_gateway="$2" '
		NR == 1 { print; next }
		$1 == "P" && $2 == route_ip && $3 == route_gateway {
			$1 = "A"
			found++
		}
		{ print }
		END { if (found != 1) exit 1 }
	' "$zt_route_state_file" > "$zt_route_state_tmp"; then
		zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir" || logger -t "zerotier" "无法清理静态路由暂存目录"
		return 1
	fi
	if ! chmod 600 "$zt_route_state_tmp" ||
	   ! mv -fT "$zt_route_state_tmp" "$zt_route_state_file"; then
		zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir" || logger -t "zerotier" "无法清理静态路由暂存目录"
		return 1
	fi
	if ! zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir"; then
		logger -t "zerotier" "静态路由状态已发布，但暂存目录清理失败"
		return 1
	fi
	zerotier_static_route_state_load
}

# Forget a pending tuple only after the kernel confirms it is absent.
zerotier_static_route_state_remove_pending() {
	[ "$#" -eq 2 ] || return 1
	zerotier_static_route_tuple_is_valid "$1" "$2" || return 1
	[ -d "$config_path" ] && [ ! -L "$config_path" ] || return 1
	zt_route_state_file="$config_path/.static-routes-state"
	[ -f "$zt_route_state_file" ] && [ ! -L "$zt_route_state_file" ] || return 1
	zerotier_create_private_stage_dir "$config_path" static-routes || return 1
	zt_route_state_stage_dir="$ZT_PRIVATE_STAGE_DIR"
	zt_route_state_tmp="$zt_route_state_stage_dir/state"
	if ! awk -v route_ip="$1" -v route_gateway="$2" '
		NR == 1 { print; next }
		$1 == "P" && $2 == route_ip && $3 == route_gateway { removed++; next }
		{ print }
		END { if (removed != 1) exit 1 }
	' "$zt_route_state_file" > "$zt_route_state_tmp"; then
		zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir" || logger -t "zerotier" "无法清理静态路由暂存目录"
		return 1
	fi
	if ! chmod 600 "$zt_route_state_tmp" ||
	   ! mv -fT "$zt_route_state_tmp" "$zt_route_state_file"; then
		zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir" || logger -t "zerotier" "无法清理静态路由暂存目录"
		return 1
	fi
	if ! zerotier_cleanup_private_stage_file "$zt_route_state_tmp" "$zt_route_state_stage_dir"; then
		logger -t "zerotier" "静态路由状态已发布，但暂存目录清理失败"
		return 1
	fi
	zerotier_static_route_state_load
}

zerotier_static_route_state_clear() {
	[ -d "$config_path" ] && [ ! -L "$config_path" ] || return 1
	zt_route_state_file="$config_path/.static-routes-state"
	if [ -e "$zt_route_state_file" ] || [ -L "$zt_route_state_file" ]; then
		[ -f "$zt_route_state_file" ] && [ ! -L "$zt_route_state_file" ] || return 1
		rm -f "$zt_route_state_file" || return 1
	fi
	zt_route_state_loaded=0
	return 0
}


rules() {
	zt0="$(zerotier_wait_interface)" || {
		logger -t "zerotier" "等待ZeroTier接口超时"
		return 1
	}
	if ! zerotier_read_nat_enabled; then
		return 1
	fi
	ip_segment=""
	if [ "$nat_enable" = "1" ]; then
		ip_segment="$(zerotier_wait_route "$zt0")" || {
			logger -t "zerotier" "等待ZeroTier内核路由超时"
			return 1
		}
	fi
	logger -t "zerotier" "zt interface $zt0 is started!"
	if ! zerotier_firewall_state_save; then
		logger -t "zerotier" "无法持久化ZeroTier网络清理状态，拒绝发布防火墙规则"
		return 1
	fi
	if ! del_rules; then
		logger -t "zerotier" "旧防火墙规则清理未完成，保留恢复状态并拒绝发布新规则"
		return 1
	fi
	if ! zerotier_add_firewall_rule -A INPUT -i "$zt0" -j ACCEPT; then
		return 1
	fi
	if ! zerotier_add_firewall_rule -A FORWARD -i "$zt0" -o "$zt0" -j ACCEPT; then
		return 1
	fi
	if ! zerotier_add_firewall_rule -A FORWARD -i "$zt0" -j ACCEPT; then
		return 1
	fi
	if [ "$nat_enable" = "1" ]; then
		if ! zerotier_add_firewall_rule -t nat -A POSTROUTING -o "$zt0" -j MASQUERADE; then
			return 1
		fi
		if ! zerotier_add_firewall_rule -t nat -A POSTROUTING -s "$ip_segment" -j MASQUERADE; then
			return 1
		fi
		if ! zero_route "add"; then
			zerotier_rollback_status=0
			logger -t "zerotier" "ZeroTier静态路由安装失败，回滚网络规则"
			if ! del_rules; then
				logger -t "zerotier" "静态路由安装失败后防火墙回滚不完整"
				zerotier_rollback_status=1
			fi
			if ! zero_route "rollback"; then
				logger -t "zerotier" "静态路由回滚未完全确认"
				zerotier_rollback_status=1
			fi
			if [ "$zerotier_rollback_status" -eq 0 ] &&
			   ! zerotier_firewall_state_clear; then
				logger -t "zerotier" "静态路由失败回滚后恢复状态无法移除"
			fi
			return 1
		fi
	fi
	return 0
}


del_rules() {
	del_rules_status=0
	zt_state_file="$config_path/.firewall-state"
	if [ -e "$zt_state_file" ] || [ -L "$zt_state_file" ]; then
		if ! zerotier_firewall_state_load; then
			logger -t "zerotier" "ZeroTier防火墙清理检查点无效，拒绝猜测待删除规则"
			return 1
		fi
		# The checkpoint describes the rules that were actually published.
		# An empty source segment means no per-source NAT rule was installed.
		zt0="$zt_state_saved_interface"
		ip_segment="$zt_state_saved_segment"
	fi
	if [ -z "$zt0" ]; then
		logger -t "zerotier" "无法确定ZeroTier接口或清理检查点，拒绝确认防火墙清理成功"
		return 1
	fi
	if [ -z "$ip_segment" ] && [ "$zt_firewall_state_checkpoint_loaded" != 1 ]; then
		if ! ip_segment="$(zerotier_kernel_route_segment "$zt0")"; then
			logger -t "zerotier" "无法读取ZeroTier内核路由，拒绝猜测源NAT清理目标"
			return 1
		fi
	fi

	if ! zerotier_delete_firewall_rule INPUT -i "$zt0" -j ACCEPT; then
		del_rules_status=1
	fi
	if ! zerotier_delete_firewall_rule FORWARD -i "$zt0" -o "$zt0" -j ACCEPT; then
		del_rules_status=1
	fi
	if ! zerotier_delete_firewall_rule FORWARD -i "$zt0" -j ACCEPT; then
		del_rules_status=1
	fi
	if ! zerotier_delete_firewall_rule -t nat POSTROUTING -o "$zt0" -j MASQUERADE; then
		del_rules_status=1
	fi
	if [ -n "$ip_segment" ]; then
		if ! zerotier_delete_firewall_rule -t nat POSTROUTING -s "$ip_segment" -j MASQUERADE; then
			del_rules_status=1
		fi
	fi
	return "$del_rules_status"
}


zero_route_entry_matches() {
	# Return 0 for the exact configured nexthop, 1 only when the
	# destination is absent, and 2 when a conflicting/unknown route exists.
	# iproute2 may omit /32 when displaying a host route.
	# A multipath route may contain several via/dev pairs on one line.
	awk -v destination="$1" -v gateway="$2" -v interface="$3" '
		function route_destination_key(value, slash) {
			slash = index(value, "/")
			if (slash == 0)
				return value "/32"
			if (substr(value, slash + 1) == "32")
				return substr(value, 1, slash - 1) "/32"
			return value
		}
		route_destination_key($1) == route_destination_key(destination) {
			destination_found = 1
			route_hop_count = 0
			line_found = 0
			# iproute2 renders multipath records as repeated "nexthop"
			# blocks. Count blocks, not only "via" tokens: an on-link leg
			# is rendered as "nexthop dev IFACE" and has no gateway.
			for (i = 2; i <= NF; i++)
				if ($i == "nexthop")
					route_hop_count++
			if (route_hop_count > 0) {
				for (i = 2; i <= NF; i++) {
					if ($i != "nexthop")
						continue
					hop_gateway = ""
					hop_interface = ""
					for (j = i + 1; j <= NF && $j != "nexthop"; j++) {
						if ($j == "via" && j < NF)
							hop_gateway = $(j + 1)
						else if ($j == "dev" && j < NF)
							hop_interface = $(j + 1)
					}
					if (hop_gateway == gateway && hop_interface == interface)
						line_found = 1
				}
			} else {
				# Legacy single-path output has no "nexthop" keyword.
				for (i = 2; i <= NF; i++) {
					if ($i != "via")
						continue
					route_hop_count++
					hop_gateway = $(i + 1)
					hop_interface = ""
					for (j = i + 2; j <= NF; j++) {
						if ($j == "dev" && j < NF) {
							hop_interface = $(j + 1)
							break
						}
					}
					if (hop_gateway == gateway && hop_interface == interface)
						line_found = 1
				}
			}
			# Linux 4.4 fib_nh_match() checks only the first nexthop when
			# deleting by gateway/device, then removes the entire FIB alias.
			# Never let a single configured leg authorize deleting an ECMP route.
			if (route_hop_count > 1)
				multipath_found = 1
			else if (route_hop_count == 1 && line_found)
				found = 1
		}
		END {
			if (multipath_found)
				exit 2
			if (found)
				exit 0
			if (destination_found)
				exit 2
			exit 1
		}
	'
}

zero_route() {
	case "$1" in
		add|del|rollback) ;;
		*) return 2 ;;
	esac
	zt_route_state_file="$config_path/.static-routes-state"
	if [ "$1" = "add" ]; then
		zt_route_add_confirmed_tuple=""
		zt_route_add_manifest_saved=0
		if ! zerotier_static_route_state_save add; then
			logger -t "zerotier" "无法安全保存静态路由恢复清单"
			return 1
		fi
		zt_route_add_manifest_saved=1
	elif [ "$1" = "del" ]; then
		zt_route_add_confirmed_tuple=""
		if [ ! -e "$zt_route_state_file" ] && [ ! -L "$zt_route_state_file" ]; then
			# Backward compatibility for older installs which predate route snapshots.
			if ! zerotier_static_route_state_save cleanup; then
				logger -t "zerotier" "无法读取旧版静态路由配置以执行清理"
				return 1
			fi
		fi
	elif [ "$1" = "rollback" ] && [ ! -e "$zt_route_state_file" ] && [ ! -L "$zt_route_state_file" ]; then
		# A failed add preflight publishes no manifest and has issued no route command.
		zt_route_add_confirmed_tuple=""
		[ "${zt_route_add_manifest_saved:-0}" -eq 0 ] && return 0
		return 1
	fi
	if ! zerotier_static_route_state_load; then
		[ "$1" = "rollback" ] && zt_route_add_confirmed_tuple=""
		logger -t "zerotier" "静态路由恢复清单无效，拒绝猜测待处理路由"
		return 1
	fi
	zt0="$zt_route_saved_interface"
	route_status=0
	zt_route_record_index=0
	while IFS= read -r zt_route_line; do
		zt_route_record_index=$((zt_route_record_index + 1))
		[ "$zt_route_record_index" -eq 1 ] && continue
		case "$zt_route_line" in
			"P "*) zt_route_record_state=P; zt_route_tuple="${zt_route_line#P }" ;;
			"A "*) zt_route_record_state=A; zt_route_tuple="${zt_route_line#A }" ;;
			*) zt_route_record_state=A; zt_route_tuple="$zt_route_line" ;;
		esac
		zero_ip="${zt_route_tuple%% *}"
		zero_route="${zt_route_tuple#* }"
		# This marker is process-local proof that the immediately preceding
		# ip route add returned success. It may promote only the exact pending
		# tuple during this invocation's compensating rollback, never a later run.
		if [ "$1" = "rollback" ] &&
		   [ "${zt_route_add_confirmed_tuple:-}" = "$zero_ip $zero_route" ]; then
			if [ "$zt_route_record_state" = P ]; then
				if zerotier_static_route_state_mark_owned "$zero_ip" "$zero_route"; then
					zt_route_add_confirmed_tuple=""
				else
					logger -t "zerotier" "无法持久化本次进程已确认添加的静态路由所有权，保留进程内证明并继续精确回滚"
				fi
				# A successful ip route add in this shell is direct ownership proof.
				# Keep it locally if durable publication failed, allowing retries.
				zt_route_record_state=A
			else
				zt_route_add_confirmed_tuple=""
			fi
		fi
		if [ "$1" = "add" ]; then
			[ "$zt_route_record_state" = P ] || {
				logger -t "zerotier" "静态路由清单包含非待安装条目，拒绝重复添加"
				return 1
			}
			if ! ip route add "$zero_ip" via "$zero_route" dev "$zt0"; then
				logger -t "zerotier" "静态路由安装失败: $zero_ip via $zero_route"
				return 1
			fi
			zt_route_add_confirmed_tuple="$zero_ip $zero_route"
			if ! zerotier_static_route_state_mark_owned "$zero_ip" "$zero_route"; then
				logger -t "zerotier" "静态路由已添加，但无法确认所有权，保留待核实清单"
				return 1
			fi
			zt_route_add_confirmed_tuple=""
			echo "$zt0"
			continue
		fi

		# A pending route was never confirmed by a successful add. An exact live
		# match can therefore belong to a concurrent process; never delete it.
		if ! route_output="$(ip route show "$zero_ip" 2>/dev/null)"; then
			logger -t "zerotier" "无法检查静态路由: $zero_ip"
			route_status=1
			continue
		fi
		if [ "$zt_route_record_state" = P ]; then
			if printf '%s\n' "$route_output" | zero_route_entry_matches "$zero_ip" "$zero_route" "$zt0"; then
				logger -t "zerotier" "待确认静态路由仍然存在，拒绝删除未确认所有权路由: $zero_ip"
				route_status=1
			else
				route_match_status=$?
				if [ "$route_match_status" -eq 1 ]; then
					if ! zerotier_static_route_state_remove_pending "$zero_ip" "$zero_route"; then
						logger -t "zerotier" "无法移除已确认不存在的待安装静态路由记录: $zero_ip"
						route_status=1
					fi
				else
					logger -t "zerotier" "待确认静态路由状态冲突或未知，保留恢复清单: $zero_ip"
					route_status=1
				fi
			fi
			continue
		fi

		# Only owned routes may be deleted. An absent route is idempotently done.
		if printf '%s\n' "$route_output" | zero_route_entry_matches "$zero_ip" "$zero_route" "$zt0"; then
			if ! ip route del "$zero_ip" via "$zero_route" dev "$zt0" >/dev/null 2>&1; then
				logger -t "zerotier" "静态路由删除失败: $zero_ip via $zero_route"
				route_status=1
				continue
			fi
			route_output="$(ip route show "$zero_ip" 2>/dev/null)" || {
				logger -t "zerotier" "无法确认静态路由已删除: $zero_ip"
				route_status=1
				continue
			}
			if printf '%s\n' "$route_output" | zero_route_entry_matches "$zero_ip" "$zero_route" "$zt0"; then
				logger -t "zerotier" "静态路由删除后仍然存在: $zero_ip via $zero_route"
				route_status=1
			else
				route_match_status=$?
				if [ "$route_match_status" -ne 1 ]; then
					logger -t "zerotier" "无法解析静态路由删除后的状态: $zero_ip"
					route_status=1
				fi
			fi
		else
			route_match_status=$?
			if [ "$route_match_status" -ne 1 ]; then
				logger -t "zerotier" "无法解析静态路由状态: $zero_ip"
				route_status=1
			fi
		fi
	done < "$zt_route_state_file"
	if [ "$1" != "add" ] && [ "$route_status" -eq 0 ]; then
		if ! zerotier_static_route_state_clear; then
			logger -t "zerotier" "静态路由已处理，但无法清除恢复清单"
			return 1
		fi
		zt_route_add_manifest_saved=0
		zt_route_add_confirmed_tuple=""
	fi
	return "$route_status"
}
# Process identity uses the executable inode, which remains unchanged when
# chmod removes execute permission from a still-running image. Refuse to
# prepare a replacement unless its configured launch image is executable.
zerotier_require_executable() {
	if [ -n "$PROG" ] && [ -f "$PROG" ] && [ -x "$PROG" ]; then
		return 0
	fi
	logger -t "zerotier" "ZeroTier executable is missing or not executable: $PROG" || :
	return 127
}

zerotier_prepare_start_config() {
	if zerotier_require_executable; then
		:
	else
		zt_executable_status=$?
		return "$zt_executable_status"
	fi
	if ! zerotier_load_start_settings; then
		logger -t "zerotier" "无法读取ZeroTier启动配置，取消本次启动"
		return 1
	fi
	if [ -n "$enablemoonserv" ] &&
	   ! zerotier_preflight_moon_settings "$enablemoonserv"; then
		logger -t "zerotier" "无法安全预检ZeroTier Moon设置，保留当前服务"
		return 1
	fi
	if ! zerotier_read_nat_enabled; then
		logger -t "zerotier" "无法读取NAT策略，保留当前ZeroTier服务"
		return 1
	fi
	if ! zerotier_preflight_static_routes; then
		logger -t "zerotier" "无法确认静态路由配置，保留当前ZeroTier服务"
		return 1
	fi
	if ! zerotier_static_route_state_preflight_cleanup; then
		logger -t "zerotier" "旧静态路由状态尚不安全，保留当前ZeroTier服务"
		return 1
	fi
	return 0
}

zerotier_launch_prepared() {
	if ! kill_z; then
		logger -t "zerotier" "旧进程未能确认退出，取消启动"
		return 1
	fi
	if ! zerotier_replay_firewall_state; then
		logger -t "zerotier" "旧网络状态尚未清理，取消新守护进程启动"
		return 1
	fi
	# Make the preflight snapshot visible only to this start_instance call.
	zt_moon_use_preflight=1
	if start_instance 'zerotier'; then
		zt_start_instance_status=0
	else
		zt_start_instance_status=$?
	fi
	zt_moon_use_preflight=0
	return "$zt_start_instance_status"
}

start_zero() {
	logger -t "zerotier" "正在启动zerotier"
	if zerotier_prepare_start_config; then
		:
	else
		zt_start_preflight_status=$?
		return "$zt_start_preflight_status"
	fi
	zerotier_launch_prepared
}
# Read a stable process identity token from /proc/PID/stat. The final
# start_time field distinguishes two processes that reused the same PID.
zerotier_read_process_start_time() {
	zt_stat_pid="$1"
	zt_stat_dir="$ZT_PROC_ROOT/$zt_stat_pid"
	[ -d "$zt_stat_dir" ] || return 1
	[ -f "$zt_stat_dir/stat" ] && [ -r "$zt_stat_dir/stat" ] || return 2
	zt_stat_summary=$(awk '
		NR != 1 { invalid = 1; next }
		NR == 1 {
			stat_line = $0
			if (sub(/^[0-9]+ \(/, "", stat_line) != 1) {
				invalid = 1
				next
			}
			close_pos = 0
			for (i = length(stat_line); i >= 1; i--) {
				if (substr(stat_line, i, 2) == ") ") {
					close_pos = i
					break
				}
			}
			if (!close_pos) {
				invalid = 1
				next
			}
			comm = substr(stat_line, 1, close_pos - 1)
			rest = substr(stat_line, close_pos + 2)
			count = split(rest, field, /[[:space:]]+/)
			if (count < 20 ||
			    field[1] !~ /^[RSDZTtXxKWPI]$/ ||
			    field[20] !~ /^[0-9]+$/ ||
			    field[20] !~ /[1-9]/) {
				invalid = 1
				next
			}
			if (comm != "zerotier-one" || field[1] ~ /^[ZXx]$/)
				print "OTHER"
			else
				print field[1], field[20]
		}
		END {
			if (invalid || NR != 1)
				exit 1
		}
	' "$zt_stat_dir/stat" 2>/dev/null) || {
		[ -d "$zt_stat_dir" ] || return 1
		return 2
	}
	case "$zt_stat_summary" in
		OTHER) return 1 ;;
		'') return 2 ;;
	esac
	set -- $zt_stat_summary
	[ "$#" -eq 2 ] || return 2
	case "$2" in ''|*[!0-9]*) return 2 ;; esac
	case "$2" in *[1-9]*) ;; *) return 2 ;; esac
	printf '%s\n' "$2"
}

# Read a stable filesystem identity with formatted stat dereference output.
zerotier_read_file_identity() {
	[ "$#" -eq 1 ] || return 2
	zt_file_identity=$(stat -L -c '%d:%i' "$1" 2>/dev/null) || return 2
	case "$zt_file_identity" in
		''|*[!0-9:]*|:*|*:|*:*:*) return 2 ;;
	esac
	printf '%s\n' "$zt_file_identity"
}

# Match only the daemon executable started by this launcher. pidof/killall
# operate on the mutable comm name and can signal unrelated same-name processes.
zerotier_process_matches() {
	zt_match_pid="$1"
	case "$zt_match_pid" in
		''|0|1|*[!0-9]*) return 1 ;;
	esac
	zt_match_proc_dir="$ZT_PROC_ROOT/$zt_match_pid"
	[ -d "$zt_match_proc_dir" ] || return 1

	# /proc/PID/stat, exe and cmdline are separate observations. Capture
	# start_time before executable/argv lookup and reject a mixed PID identity.
	zt_match_start_before=$(zerotier_read_process_start_time "$zt_match_pid") || return $?

	zt_match_exe_path="$zt_match_proc_dir/exe"
	if [ ! -L "$zt_match_exe_path" ]; then
		[ -d "$zt_match_proc_dir" ] || return 1
		if zt_match_comm=$(cat "$zt_match_proc_dir/comm" 2>/dev/null); then
			[ "$zt_match_comm" = "zerotier-one" ] && return 2
			return 1
		fi
		return 2
	fi
	if zt_match_exe=$(zerotier_read_file_identity "$zt_match_exe_path"); then
		:
	else
		[ -d "$zt_match_proc_dir" ] || return 1
		return 2
	fi
	zt_match_exe_matches=0
	if zt_match_expected_exe=$(zerotier_read_file_identity "$PROG"); then
		:
	else
		return 2
	fi
	if [ "$zt_match_exe" = "$zt_match_expected_exe" ]; then
		zt_match_exe_matches=1
	else
		# A daemon may still be running from an executable that was replaced
		# or unlinked on disk. If comm still identifies ZeroTier, inspect argv
		# and return UNKNOWN rather than falsely claiming it is absent.
		if zt_match_comm=$(cat "$zt_match_proc_dir/comm" 2>/dev/null); then
			[ "$zt_match_comm" = "zerotier-one" ] || return 1
		else
			[ -d "$zt_match_proc_dir" ] || return 1
			return 2
		fi
	fi
	zt_match_cmdline="$zt_match_proc_dir/cmdline"
	# procfs cmdline pseudo-files report st_size=0 even when argv bytes are readable.
	# The complete NUL-delimited hexdump below distinguishes empty from valid argv.
	if [ ! -f "$zt_match_cmdline" ] || [ ! -r "$zt_match_cmdline" ]; then
		[ -d "$zt_match_proc_dir" ] || return 1
		return 2
	fi
	# Compare the complete procfs argv byte stream. Line conversion and shell
	# command substitution can erase a trailing empty argv element, allowing
	# an extra NUL-delimited argument to masquerade as the expected two args.
	if zt_match_cmdline_dump=$(hexdump -v -e '1/1 "%02x"' "$zt_match_cmdline" 2>/dev/null); then
		:
	else
		[ -d "$zt_match_proc_dir" ] || return 1
		return 2
	fi
	if zt_match_expected_cmdline_dump=$(
		printf '%s\000%s\000' "$PROG" "$config_path" |
			hexdump -v -e '1/1 "%02x"' 2>/dev/null
	); then
		:
	else
		return 2
	fi
	case "$zt_match_cmdline_dump" in
		*[!0]*) ;;
		*) return 2 ;;
	esac
	[ "$zt_match_cmdline_dump" = "$zt_match_expected_cmdline_dump" ] || return 1

	# Matching comm/argv with a different executable inode may be the old
	# daemon after an on-disk update. It is unsafe to signal or call absent.
	[ "$zt_match_exe_matches" -eq 1 ] || return 2

	zt_match_start_after=$(zerotier_read_process_start_time "$zt_match_pid") || return $?
	[ "$zt_match_start_after" = "$zt_match_start_before" ] || return 2

	# execve keeps PID and start_time unchanged. Re-read the exact argv bytes
	# after the first identity bracket before checking the executable again.
	if zt_match_cmdline_final=$(hexdump -v -e '1/1 "%02x"' "$zt_match_cmdline" 2>/dev/null); then
		:
	else
		[ -d "$zt_match_proc_dir" ] || return 1
		return 2
	fi
	[ "$zt_match_cmdline_final" = "$zt_match_cmdline_dump" ] || return 2
	# Recheck the image after argv: execve may preserve PID/start_time and argv
	# while replacing only the executable between procfs observations.
	if zt_match_exe_verified=$(zerotier_read_file_identity "$zt_match_exe_path"); then
		:
	else
		[ -d "$zt_match_proc_dir" ] || return 1
		return 2
	fi
	if zt_match_expected_exe_verified=$(zerotier_read_file_identity "$PROG"); then
		:
	else
		return 2
	fi
	[ "$zt_match_exe_verified" = "$zt_match_exe" ] || return 2
	[ "$zt_match_exe_verified" = "$zt_match_expected_exe_verified" ] || return 2
	zt_match_start_final=$(zerotier_read_process_start_time "$zt_match_pid") || return $?
	[ "$zt_match_start_final" = "$zt_match_start_after" ] || return 2
	return 0
}

# Return newline-separated exact executable PIDs. Incomplete procfs metadata
# is UNKNOWN (2), never proof that the managed daemon is absent.
zerotier_process_pids() {
	local zt_proc_dir zt_scan_pid zt_scan_status zt_candidate_records
	local zt_candidate_record zt_candidate_start zt_validation_pid
	local zt_saved_start zt_validation_status zt_verified_pids zt_verified_pid

	[ -d "$ZT_PROC_ROOT" ] && [ ! -L "$ZT_PROC_ROOT" ] &&
		[ -r "$ZT_PROC_ROOT" ] && [ -x "$ZT_PROC_ROOT" ] || return 2
	# A readable but empty/partial procfs root (for example only PID 1)
	# cannot prove ABSENT. Require at least one non-init task directory.
	zt_numeric_found=0
	zt_candidate_records=
	zt_verified_pids=
	for zt_proc_dir in "$ZT_PROC_ROOT"/[0-9]*; do
		[ -d "$zt_proc_dir" ] || continue
		zt_scan_pid="${zt_proc_dir##*/}"
		case "$zt_scan_pid" in
			''|*[!0-9]*) continue ;;
		esac
		[ "$zt_scan_pid" -gt 1 ] 2>/dev/null || continue
		zt_numeric_found=1
		if zerotier_process_matches "$zt_scan_pid"; then
			zt_candidate_start="$zt_match_start_final"
			case " $zt_candidate_records " in
				*" $zt_scan_pid:"*) return 2 ;;
			esac
			if [ -n "$zt_candidate_records" ]; then
				zt_candidate_records="$zt_candidate_records $zt_scan_pid:$zt_candidate_start"
			else
				zt_candidate_records="$zt_scan_pid:$zt_candidate_start"
			fi
		else
			zt_scan_status=$?
			case "$zt_scan_status" in
				1) ;;
				*) return 2 ;;
			esac
		fi
	done
	[ "$zt_numeric_found" -eq 1 ] || return 2

	# Later PID executable/argv reads may overlap reuse of an earlier match.
	# Revalidate every captured generation before emitting any PID.
	for zt_candidate_record in $zt_candidate_records; do
		case "$zt_candidate_record" in
			*:* )
				zt_validation_pid=${zt_candidate_record%%:*}
				zt_saved_start=${zt_candidate_record#*:}
				;;
			*) return 2 ;;
		esac
		case "$zt_validation_pid" in ''|0|1|*[!0-9]*) return 2 ;; esac
		case "$zt_saved_start" in ''|*[!0-9]*) return 2 ;; esac

		if zerotier_process_matches "$zt_validation_pid"; then
			[ "$zt_match_start_final" = "$zt_saved_start" ] || return 2
			[ -d "$ZT_PROC_ROOT/$zt_validation_pid" ] || continue
			if [ -n "$zt_verified_pids" ]; then
				zt_verified_pids="$zt_verified_pids $zt_validation_pid"
			else
				zt_verified_pids="$zt_validation_pid"
			fi
		else
			zt_validation_status=$?
			case "$zt_validation_status" in
				1)
					# The original PID generation no longer matches. A recycled
					# unrelated process must not enter the daemon snapshot.
					continue
					;;
				2)
					# An extant candidate whose identity cannot be read makes the
					# complete process snapshot UNKNOWN.
					[ -d "$ZT_PROC_ROOT/$zt_validation_pid" ] || continue
					return 2
					;;
				*) return 2 ;;
			esac
		fi
	done

	# A non-empty first pass followed only by vanished candidates is not
	# proof of ABSENT for this sample.
	if [ -n "$zt_candidate_records" ]; then
		[ -n "$zt_verified_pids" ] || return 2
	fi
	for zt_verified_pid in $zt_verified_pids; do
		printf '%s\n' "$zt_verified_pid" || return 2
	done
	return 0
}
zerotier_process_state() {
	if zt_process_pids=$(zerotier_process_pids); then
		:
	else
		return $?
	fi
	[ -n "$zt_process_pids" ] && return 0
	return 1
}

# Re-enumerate and revalidate every PID immediately before signalling it.
# A stale PID or unreadable executable identity is never signalled.
zerotier_signal_all() {
	zt_signal="$1"
	case "$zt_signal" in TERM|KILL) ;; *) return 1 ;; esac
	zt_signal_pids=$(zerotier_process_pids) || return $?
	for zt_signal_pid in $zt_signal_pids; do
		if zerotier_process_matches "$zt_signal_pid"; then
			if ! kill "-$zt_signal" "$zt_signal_pid" >/dev/null 2>&1; then
				[ -d "$ZT_PROC_ROOT/$zt_signal_pid" ] || continue
				return 2
			fi
		else
			zt_signal_match_status=$?
			case "$zt_signal_match_status" in
				1) continue ;;
				*) return 2 ;;
			esac
		fi
	done
	return 0
}

zerotier_wait_stopped() {
	zerotier_wait=0
	while [ "$zerotier_wait" -lt 5 ]; do
		if zerotier_process_state; then
			zerotier_state=0
		else
			zerotier_state=$?
		fi
		case "$zerotier_state" in
			0)
				if ! sleep 1; then
					logger -t "zerotier" "等待ZeroTier进程退出时sleep失败，拒绝升级信号"
					return 2
				fi
				zerotier_wait=$((zerotier_wait + 1))
				;;
			1)
				return 0
				;;
			*)
				return 2
				;;
		esac
	done
	if zerotier_process_state; then
		return 1
	else
		zerotier_state=$?
	fi
	case "$zerotier_state" in
		1) return 0 ;;
		2) return 2 ;;
		*) return 1 ;;
	esac
}

kill_z() {
	if zerotier_process_state; then
		zerotier_state=0
	else
		zerotier_state=$?
	fi
	case "$zerotier_state" in
		1) return 0 ;;
		2)
			logger -t "zerotier" "无法读取ZeroTier进程身份，拒绝发送信号"
			return 1
			;;
	esac

	logger -t "zerotier" "关闭进程..."
	zerotier_signal_all TERM || {
		logger -t "zerotier" "TERM阶段ZeroTier进程身份变为未知，停止升级信号。"
		return 1
	}
	if zerotier_wait_stopped; then
		return 0
	else
		zerotier_stop_state=$?
	fi
	if [ "$zerotier_stop_state" -ne 1 ]; then
		logger -t "zerotier" "停止期间进程身份变为未知，拒绝升级信号"
		return 1
	fi

	logger -t "zerotier" "进程未响应TERM，尝试强制停止..."
	zerotier_signal_all KILL || {
		logger -t "zerotier" "SIGKILL阶段ZeroTier进程身份变为未知。"
		return 1
	}
	if zerotier_wait_stopped; then
		return 0
	else
		zerotier_stop_state=$?
	fi
	case "$zerotier_stop_state" in
		1)
			logger -t "zerotier" "ZeroTier守护进程在SIGKILL后仍运行"
			return 1
			;;
		*)
			logger -t "zerotier" "SIGKILL后无法确认ZeroTier进程状态"
			return 1
			;;
	esac
}

stop_zero() {
	# Capture the virtual interface while zerotier-one still owns it. The
	# interface can disappear as soon as the daemon exits, but both firewall
	# and static-route cleanup must use the original interface name.
	if [ -z "$zt0" ]; then
		zt0="$(zerotier_interface_name)"
	fi
	zt_state_file="$config_path/.firewall-state"
	ip_segment=""
	# A validated checkpoint is authoritative and does not need a live route
	# lookup. Legacy installations must distinguish an empty route table from
	# an unreadable one before stopping the daemon or publishing new state.
	if [ ! -e "$zt_state_file" ] && [ ! -L "$zt_state_file" ] &&
	   [ -n "$zt0" ]; then
		if ! ip_segment="$(zerotier_kernel_route_segment "$zt0")"; then
			logger -t "zerotier" "无法读取ZeroTier内核路由，保留当前服务与持久配置"
			return 1
		fi
	fi
	if [ -e "$zt_state_file" ] || [ -L "$zt_state_file" ]; then
		# Even with a current route, a corrupt checkpoint may describe older
		# source-NAT rules that cannot be reconstructed from the live route.
		if ! zerotier_firewall_state_load; then
			if ! zerotier_firewall_state_recover_prefix; then
				logger -t "zerotier" "ZeroTier防火墙恢复检查点无效，拒绝停止并保留现有网络状态"
				return 1
			fi
			logger -t "zerotier" "已验证防火墙检查点前缀，丢弃尾随损坏记录并重建恢复状态"
		fi
		# The checkpoint is the exact tuple used when this firewall
		# ruleset was published. A live route may already describe a new
		# network and must never overwrite the saved cleanup identity.
		zt0="$zt_state_saved_interface"
		ip_segment="$zt_state_saved_segment"
	fi
	zt_route_state_file="$config_path/.static-routes-state"
	zt_route_state_present=0
	if [ -e "$zt_route_state_file" ] || [ -L "$zt_route_state_file" ]; then
		if ! zerotier_static_route_state_load; then
			logger -t "zerotier" "ZeroTier静态路由恢复清单无效，保留守护进程与持久配置"
			return 1
		fi
		if [ -n "$zt0" ] && [ "$zt0" != "$zt_route_saved_interface" ]; then
			logger -t "zerotier" "防火墙与静态路由恢复清单接口不一致"
			return 1
		fi
		zt0="$zt_route_saved_interface"
		zt_route_state_present=1
		if [ -z "$ip_segment" ] &&
		   [ "$zt_firewall_state_checkpoint_loaded" != 1 ]; then
			if ! ip_segment="$(zerotier_kernel_route_segment "$zt0")"; then
				logger -t "zerotier" "无法读取ZeroTier内核路由，保留当前服务与持久配置"
				return 1
			fi
		fi
	fi
	if [ -z "$zt0" ]; then
		logger -t "zerotier" "无法确认ZeroTier接口或防火墙清理检查点，保留当前服务与持久配置"
		return 1
	fi
	if ! zerotier_read_nat_enabled; then
		logger -t "zerotier" "无法读取NAT策略，保留当前ZeroTier服务"
		return 1
	fi
	if [ "$zt_route_state_present" != 1 ] &&
	   ! zerotier_preflight_static_routes; then
		logger -t "zerotier" "无法确认旧版静态路由配置，保留当前ZeroTier服务"
		return 1
	fi
	if [ "$nat_enable" = "1" ] && [ -z "$ip_segment" ]; then
		logger -t "zerotier" "无法在停止前读取ZeroTier内核路由，保留守护进程与网络配置"
		return 1
	fi
	if ! zerotier_static_route_state_preflight_cleanup; then
		logger -t "zerotier" "旧静态路由状态不明确，保留当前ZeroTier服务与持久配置"
		return 1
	fi
	if [ -n "$zt0" ] && ! zerotier_firewall_state_save; then
		logger -t "zerotier" "无法安全保存防火墙清理状态，拒绝停止ZeroTier"
		return 1
	fi

	# Keep the persistent identity/configuration and live network state intact
	# unless the daemon is confirmed absent.
	if ! kill_z; then
		logger -t "zerotier" "无法确认ZeroTier已停止，保留配置与网络规则"
		return 1
	fi
	if ! del_rules; then
		logger -t "zerotier" "无法确认ZeroTier防火墙规则已清理，保留清理状态与持久配置"
		return 1
	fi
	if ! zero_route "del"; then
		logger -t "zerotier" "无法确认ZeroTier静态路由已清理，保留持久身份与配置"
		return 1
	fi
	rm -rf "$config_path"
}

#创建moon节点
zerotier_moon_ipv4_is_valid() {
	[ "$#" -eq 1 ] || return 1
	printf '%s\n' "$1" | awk -F. '
		# A stable endpoint is exactly one address, not multiple newline-
		# separated records accepted independently by the remaining checks.
		NR != 1 || NF != 4 { exit 1 }
		{
			for (i = 1; i <= 4; ++i) {
				if ($i !~ /^[0-9][0-9]?[0-9]?$/ || $i + 0 > 255 ||
				    ($i ~ /^0[0-9]+$/))
					exit 1
			}
			# Moon endpoints must be unicast IPv4 destinations. The entire
			# 224/4 and 240/4 ranges are multicast/reserved, not node endpoints.
			if ($1 + 0 == 0 || $1 + 0 == 127 || $1 + 0 >= 224 || $4 + 0 == 0)
				exit 1
		}
	'
}

zerotier_rollback_moon_create() {
	zt_moon_create_rollback_status=0
	if [ "$zt_moon_create_moon_publish_attempted" -eq 1 ]; then
		if [ "$zt_moon_create_old_moon_present" -eq 1 ]; then
			ln -fT "$zt_moon_create_moon_backup" "$zt_moon_create_moon_file" || zt_moon_create_rollback_status=1
		else
			rm -f "$zt_moon_create_moon_file" || zt_moon_create_rollback_status=1
		fi
	fi
	if [ "$zt_moon_create_json_publish_attempted" -eq 1 ]; then
		if [ "$zt_moon_create_old_json_present" -eq 1 ]; then
			ln -fT "$zt_moon_create_json_backup" "$zt_moon_create_json_file" || zt_moon_create_rollback_status=1
		else
			rm -f "$zt_moon_create_json_file" || zt_moon_create_rollback_status=1
		fi
	fi
	if [ "$zt_moon_create_nvram_attempted" -eq 1 ]; then
		if ! nvram set zerotiermoon_id="$zt_moon_create_old_id" || ! nvram commit; then
			logger -t "zerotier" "Moon身份NVRAM回滚失败"
			zt_moon_create_rollback_status=1
		fi
	fi
	if [ "$zt_moon_create_rollback_status" -eq 0 ]; then
		rm -rf "$zt_moon_create_stage_dir" || zt_moon_create_rollback_status=1
	fi
	if [ "$zt_moon_create_rollback_status" -ne 0 ]; then
		logger -t "zerotier" "Moon创建事务回滚不完整，保留私有备份目录: $zt_moon_create_stage_dir"
	fi
	return "$zt_moon_create_rollback_status"
}

creat_moon() {
	if [ "${zt_moon_use_preflight:-0}" = 1 ]; then
		moonip="$zt_moon_create_ip_snapshot"
		zt_moon_create_old_id="$zt_moon_create_old_id_snapshot"
	else
		if ! zerotier_preflight_moon_settings 1; then
			return 1
		fi
		moonip="$zt_moon_create_ip_snapshot"
		zt_moon_create_old_id="$zt_moon_create_old_id_snapshot"
	fi
	ip_addr="$moonip"
	if ! zerotier_moon_ipv4_is_valid "$ip_addr"; then
		logger -t "zerotier" "ZeroTier Moon地址不是有效IPv4地址"
		return 1
	fi

	zt_moon_create_identity_public="$config_path/identity.public"
	zt_moon_create_moon_dir="$config_path/moons.d"
	zt_moon_create_json_file="$config_path/moon.json"
	if [ -L "$config_path" ] || [ ! -d "$config_path" ] ||
	   [ -L "$zt_moon_create_identity_public" ] ||
	   [ ! -f "$zt_moon_create_identity_public" ]; then
		logger -t "zerotier" "ZeroTier Moon身份文件或配置目录不安全"
		return 1
	fi
	if [ -L "$zt_moon_create_moon_dir" ] ||
	   { [ -e "$zt_moon_create_moon_dir" ] && [ ! -d "$zt_moon_create_moon_dir" ]; }; then
		logger -t "zerotier" "ZeroTier Moon签名目录不安全"
		return 1
	fi
	if [ -L "$zt_moon_create_json_file" ] ||
	   { [ -e "$zt_moon_create_json_file" ] && [ ! -f "$zt_moon_create_json_file" ]; }; then
		logger -t "zerotier" "ZeroTier Moon JSON目标不安全"
		return 1
	fi
	if ! mkdir -p "$zt_moon_create_moon_dir" || ! chmod 700 "$zt_moon_create_moon_dir"; then
		logger -t "zerotier" "无法创建或保护ZeroTier Moon签名目录"
		return 1
	fi

	zerotier_create_private_stage_dir "$config_path" moon-create || return 1
	zt_moon_create_stage_dir="$ZT_PRIVATE_STAGE_DIR"
	zt_moon_create_json_stage="$zt_moon_create_stage_dir/moon.json"
	if ! "$PROGIDT" initmoon "$zt_moon_create_identity_public" > "$zt_moon_create_json_stage"; then
		logger -t "zerotier" "ZeroTier Moon JSON初始化失败"
		rm -rf "$zt_moon_create_stage_dir"
		return 1
	fi
	# The endpoint is restricted to numeric IPv4 dotted-quad above, so it
	# cannot inject sed replacement syntax. Check sed's status directly.
	if ! sed -i "s/\"stableEndpoints\"[[:space:]]*:[[:space:]]*\[\]/\"stableEndpoints\": [ \"$ip_addr\/9993\" ]/" "$zt_moon_create_json_stage"; then
		logger -t "zerotier" "ZeroTier Moon端点写入失败"
		rm -rf "$zt_moon_create_stage_dir"
		return 1
	fi
	if ! grep -F "\"$ip_addr/9993\"" "$zt_moon_create_json_stage" >/dev/null 2>&1; then
		logger -t "zerotier" "ZeroTier Moon JSON缺少已配置端点"
		rm -rf "$zt_moon_create_stage_dir"
		return 1
	fi

	zt_moon_create_id="$(awk -F '"' '/"id"[[:space:]]*:/ { print $4; exit }' "$zt_moon_create_json_stage")"
	case "$zt_moon_create_id" in
		*[!0123456789abcdefABCDEF]*)
			logger -t "zerotier" "ZeroTier Moon初始化结果包含无效身份地址"
			rm -rf "$zt_moon_create_stage_dir"
			return 1
			;;
	esac
	if [ "${#zt_moon_create_id}" -ne 10 ]; then
		logger -t "zerotier" "ZeroTier Moon初始化结果身份地址长度无效"
		rm -rf "$zt_moon_create_stage_dir"
		return 1
	fi

	zt_moon_create_moon_stage="$zt_moon_create_stage_dir/000000$zt_moon_create_id.moon"
	if ! (cd "$zt_moon_create_stage_dir" && "$PROGIDT" genmoon "$zt_moon_create_json_stage"); then
		logger -t "zerotier" "ZeroTier Moon签名生成失败"
		rm -rf "$zt_moon_create_stage_dir"
		return 1
	fi
	if [ ! -s "$zt_moon_create_moon_stage" ]; then
		logger -t "zerotier" "ZeroTier Moon签名输出不存在或为空"
		rm -rf "$zt_moon_create_stage_dir"
		return 1
	fi
	if ! chmod 600 "$zt_moon_create_json_stage" "$zt_moon_create_moon_stage"; then
		logger -t "zerotier" "无法保护ZeroTier Moon生成文件"
		rm -rf "$zt_moon_create_stage_dir"
		return 1
	fi

	zt_moon_create_moon_file="$zt_moon_create_moon_dir/000000$zt_moon_create_id.moon"
	if [ -L "$zt_moon_create_moon_file" ] ||
	   { [ -e "$zt_moon_create_moon_file" ] && [ ! -f "$zt_moon_create_moon_file" ]; }; then
		logger -t "zerotier" "ZeroTier Moon签名目标不安全"
		rm -rf "$zt_moon_create_stage_dir"
		return 1
	fi
	zt_moon_create_moon_backup="$zt_moon_create_stage_dir/moon-file.previous"
	zt_moon_create_json_backup="$zt_moon_create_stage_dir/moon-json.previous"
	zt_moon_create_old_moon_present=0
	zt_moon_create_old_json_present=0
	zt_moon_create_moon_publish_attempted=0
	zt_moon_create_json_publish_attempted=0
	zt_moon_create_nvram_attempted=0
	if [ -e "$zt_moon_create_moon_file" ]; then
		if ! ln "$zt_moon_create_moon_file" "$zt_moon_create_moon_backup"; then
			logger -t "zerotier" "无法备份现有ZeroTier Moon签名"
			rm -rf "$zt_moon_create_stage_dir"
			return 1
		fi
		zt_moon_create_old_moon_present=1
	fi
	if [ -e "$zt_moon_create_json_file" ]; then
		if ! ln "$zt_moon_create_json_file" "$zt_moon_create_json_backup"; then
			logger -t "zerotier" "无法备份现有ZeroTier Moon JSON"
			rm -rf "$zt_moon_create_stage_dir"
			return 1
		fi
		zt_moon_create_old_json_present=1
	fi

	zt_moon_create_moon_publish_attempted=1
	if ! mv -fT "$zt_moon_create_moon_stage" "$zt_moon_create_moon_file"; then
		logger -t "zerotier" "ZeroTier Moon签名发布失败"
		zerotier_rollback_moon_create
		return 1
	fi
	zt_moon_create_json_publish_attempted=1
	if ! mv -fT "$zt_moon_create_json_stage" "$zt_moon_create_json_file"; then
		logger -t "zerotier" "ZeroTier Moon JSON发布失败"
		zerotier_rollback_moon_create
		return 1
	fi

	zt_moon_create_nvram_attempted=1
	if ! nvram set zerotiermoon_id="$zt_moon_create_id" || ! nvram commit; then
		logger -t "zerotier" "ZeroTier Moon身份配置持久化失败"
		zerotier_rollback_moon_create
		return 1
	fi
	if ! rm -rf "$zt_moon_create_stage_dir"; then
		logger -t "zerotier" "ZeroTier Moon创建成功但临时备份目录清理失败"
		return 1
	fi
	logger -t "zerotier" "ZeroTier Moon节点创建完成: $zt_moon_create_id"
	return 0
}

zerotier_rollback_moon_remove() {
	zt_moon_remove_rollback_status=0
	if [ "$zt_moon_remove_old_file_present" -eq 1 ]; then
		ln -fT "$zt_moon_remove_file_backup" "$zt_moon_remove_file" || zt_moon_remove_rollback_status=1
	else
		rm -f "$zt_moon_remove_file" || zt_moon_remove_rollback_status=1
	fi
	if [ "$zt_moon_remove_old_json_present" -eq 1 ]; then
		ln -fT "$zt_moon_remove_json_backup" "$zt_moon_remove_json" || zt_moon_remove_rollback_status=1
	else
		rm -f "$zt_moon_remove_json" || zt_moon_remove_rollback_status=1
	fi
	if [ "$zt_moon_remove_nvram_attempted" -eq 1 ]; then
		if ! nvram set zerotiermoon_id="$zt_moon_remove_old_id" || ! nvram commit; then
			logger -t "zerotier" "Moon身份NVRAM回滚失败"
			zt_moon_remove_rollback_status=1
		fi
	fi
	if [ "$zt_moon_remove_rollback_status" -eq 0 ]; then
		rm -rf "$zt_moon_remove_stage_dir" || zt_moon_remove_rollback_status=1
	else
		logger -t "zerotier" "Moon清理事务回滚不完整，保留临时备份目录: $zt_moon_remove_stage_dir"
	fi
	return "$zt_moon_remove_rollback_status"
}

remove_moon() {
	if [ "${zt_moon_use_preflight:-0}" = 1 ]; then
		zt_moon_remove_old_id="$zt_moon_remove_old_id_snapshot"
	else
		if ! zerotier_preflight_moon_settings 0; then
			return 1
		fi
		zt_moon_remove_old_id="$zt_moon_remove_old_id_snapshot"
	fi
	[ -n "$zt_moon_remove_old_id" ] || return 0
	case "$zt_moon_remove_old_id" in
		*[!0123456789abcdefABCDEF]*)
			logger -t "zerotier" "ZeroTier Moon身份地址无效"
			return 1
			;;
	esac
	if [ "${#zt_moon_remove_old_id}" -ne 10 ]; then
		logger -t "zerotier" "ZeroTier Moon身份地址长度无效"
		return 1
	fi

	zt_moon_remove_dir="$config_path/moons.d"
	zt_moon_remove_file="$zt_moon_remove_dir/000000$zt_moon_remove_old_id.moon"
	zt_moon_remove_json="$config_path/moon.json"
	if [ -L "$config_path" ] || [ ! -d "$config_path" ] ||
	   [ -L "$zt_moon_remove_dir" ] ||
	   { [ -e "$zt_moon_remove_dir" ] && [ ! -d "$zt_moon_remove_dir" ]; } ||
	   [ -L "$zt_moon_remove_file" ] ||
	   { [ -e "$zt_moon_remove_file" ] && [ ! -f "$zt_moon_remove_file" ]; } ||
	   [ -L "$zt_moon_remove_json" ] ||
	   { [ -e "$zt_moon_remove_json" ] && [ ! -f "$zt_moon_remove_json" ]; }; then
		logger -t "zerotier" "Moon清理目标路径不安全"
		return 1
	fi

	zerotier_create_private_stage_dir "$config_path" moon-remove || return 1
	zt_moon_remove_stage_dir="$ZT_PRIVATE_STAGE_DIR"
	chmod 700 "$zt_moon_remove_stage_dir" || { rm -rf "$zt_moon_remove_stage_dir"; return 1; }
	zt_moon_remove_file_backup="$zt_moon_remove_stage_dir/moon-file.previous"
	zt_moon_remove_json_backup="$zt_moon_remove_stage_dir/moon-json.previous"
	zt_moon_remove_old_file_present=0
	zt_moon_remove_old_json_present=0
	zt_moon_remove_nvram_attempted=0
	if [ -e "$zt_moon_remove_file" ]; then
		if ! ln "$zt_moon_remove_file" "$zt_moon_remove_file_backup"; then
			logger -t "zerotier" "无法备份Moon签名文件"
			rm -rf "$zt_moon_remove_stage_dir"
			return 1
		fi
		zt_moon_remove_old_file_present=1
	fi
	if [ -e "$zt_moon_remove_json" ]; then
		if ! ln "$zt_moon_remove_json" "$zt_moon_remove_json_backup"; then
			logger -t "zerotier" "无法备份Moon JSON"
			rm -rf "$zt_moon_remove_stage_dir"
			return 1
		fi
		zt_moon_remove_old_json_present=1
	fi

	zt_moon_remove_nvram_attempted=1
	if ! nvram set zerotiermoon_id="" || ! nvram commit; then
		logger -t "zerotier" "ZeroTier Moon身份配置清理失败"
		zerotier_rollback_moon_remove
		return 1
	fi
	if ! rm -f "$zt_moon_remove_file" "$zt_moon_remove_json"; then
		logger -t "zerotier" "ZeroTier Moon文件清理失败"
		zerotier_rollback_moon_remove
		return 1
	fi
	if ! rm -rf "$zt_moon_remove_stage_dir"; then
		logger -t "zerotier" "Moon清理临时目录删除失败"
		return 1
	fi
	return 0
}


# One stable private inode serializes all public service transitions.
zerotier_lifecycle_lock_path() { echo "$ZT_LIFECYCLE_LOCK_FILE"; }

zerotier_lifecycle_lock_prepare() {
	zt_lock_file="$1"
	[ -n "$zt_lock_file" ] || return 1
	case "$zt_lock_file" in
		*/*) zt_lock_dir="${zt_lock_file%/*}" ;;
		*) zt_lock_dir=. ;;
	esac
	[ -n "$zt_lock_dir" ] || zt_lock_dir=/
	case "$zt_lock_dir" in
		*/*) zt_lock_parent_dir="${zt_lock_dir%/*}" ;;
		*) zt_lock_parent_dir=. ;;
	esac
	[ -n "$zt_lock_parent_dir" ] || zt_lock_parent_dir=/
	zt_lock_uid="$(id -u)" || return 1

	# /var/lock is shared and sticky. PID 1 reserves the private child before
	# mdev coldplug so an unprivileged process cannot squat on its pathname.
	if [ -L "$zt_lock_parent_dir" ] || [ ! -d "$zt_lock_parent_dir" ]; then
		logger -t "zerotier" "ZeroTier lifecycle lock parent directory is unsafe"
		return 1
	fi
	zt_parent_info="$(stat -c '%u %a' "$zt_lock_parent_dir")" || return 1
	set -- $zt_parent_info
	if [ "$#" -ne 2 ] || [ "$1" != "$zt_lock_uid" ] || [ "$2" != 1777 ]; then
		logger -t "zerotier" "ZeroTier lifecycle lock parent must be owned and sticky mode 1777"
		return 1
	fi

	if [ -L "$zt_lock_dir" ] || [ ! -d "$zt_lock_dir" ]; then
		logger -t "zerotier" "ZeroTier private lifecycle lock directory is unsafe"
		return 1
	fi
	zt_dir_info="$(stat -c '%u %a' "$zt_lock_dir")" || return 1
	set -- $zt_dir_info
	if [ "$#" -ne 2 ] || [ "$1" != "$zt_lock_uid" ] || [ "$2" != 700 ]; then
		logger -t "zerotier" "ZeroTier private lifecycle lock directory owner or mode is unsafe"
		return 1
	fi

	if [ -L "$zt_lock_file" ]; then
		logger -t "zerotier" "ZeroTier lifecycle lock cannot be a symlink"
		return 1
	fi
	if [ ! -e "$zt_lock_file" ]; then
		(umask 077; set -C; : > "$zt_lock_file") 2>/dev/null || :
	fi
	if [ -L "$zt_lock_file" ] || [ ! -f "$zt_lock_file" ]; then return 1; fi
	zt_file_info="$(stat -c '%u %a %h' "$zt_lock_file")" || return 1
	set -- $zt_file_info
	if [ "$#" -ne 3 ] || [ "$1" != "$zt_lock_uid" ] ||
	   [ "$2" != 600 ] || [ "$3" != 1 ]; then
		logger -t "zerotier" "ZeroTier lifecycle lock owner, mode or link count is unsafe"
		return 1
	fi
	return 0
}

# BusyBox 1.24 flock supports descriptor mode. Bound contention waits so RC
# callers cannot stall PID 1 indefinitely, and never proceed without flock.
zerotier_lifecycle_lock_execute() {
	zt_lock_file="$1"
	zt_wait_seconds="${2:-10}"
	shift 2
	case "$zt_wait_seconds" in ''|*[!0-9]*) return 1 ;; esac
	[ "$#" -gt 0 ] || return 1
	if ( : <&9 ) 2>/dev/null || ( : >&9 ) 2>/dev/null; then
		logger -t "zerotier" "Lifecycle lock FD 9 is already occupied"
		return 1
	fi
	zt_old_umask="$(umask)"
	umask 077
	if ! exec 9>>"$zt_lock_file"; then
		umask "$zt_old_umask"
		return 1
	fi
	umask "$zt_old_umask"
	zt_lock_attempt=0
	while :; do
		if flock -n 9; then break; else zt_flock_status=$?; fi
		case "$zt_flock_status" in
			1) ;;
			127) exec 9>&-; logger -t "zerotier" "flock unavailable; refusing unlocked operation"; return 127 ;;
			*) exec 9>&-; return "$zt_flock_status" ;;
		esac
		if [ "$zt_lock_attempt" -ge "$zt_wait_seconds" ]; then
			exec 9>&-
			logger -t "zerotier" "Timed out waiting for ZeroTier lifecycle lock"
			return 1
		fi
		zt_lock_attempt=$((zt_lock_attempt + 1))
		sleep 1
	done
	if "$@"; then zt_action_status=0; else zt_action_status=$?; fi
	exec 9>&-
	return "$zt_action_status"
}

zerotier_read_enable_state() {
	if zt_enable_value="$(nvram get_checked zerotier_enable)"; then
		case "$zt_enable_value" in ''|0|1) return 0 ;; *) return 22 ;; esac
	else
		zt_enable_status=$?
	fi
	logger -t "zerotier" "Cannot read ZeroTier enable selector (status=$zt_enable_status)"
	[ "$zt_enable_status" -ne 0 ] || zt_enable_status=1
	return "$zt_enable_status"
}

zerotier_lifecycle_locked_action() {
	case "$1" in
		start) start_zero ;;
		stop) stop_zero ;;
		restart)
			# Validate every replacement setting before touching the old daemon.
			zerotier_read_enable_state || return $?
			if [ "$zt_enable_value" = 1 ]; then
				if zerotier_prepare_start_config; then
					:
				else
					zt_restart_preflight_status=$?
					return "$zt_restart_preflight_status"
				fi
			fi
			if stop_zero; then :; else zt_restart_stop_status=$?; return "$zt_restart_stop_status"; fi
			[ "$zt_enable_value" = 1 ] || return 0
			zerotier_launch_prepared
			;;
		*) return 2 ;;
	esac
}

zerotier_lifecycle_lock_run() {
	zt_action="$1"
	zt_wait_seconds="${2:-10}"
	case "$zt_action" in start|stop|restart) ;; *) return 2 ;; esac
	zt_lock_file="$(zerotier_lifecycle_lock_path)" || return 1
	zerotier_lifecycle_lock_prepare "$zt_lock_file" || {
		logger -t "zerotier" "Lifecycle lock preparation failed; refusing transition"
		return 1
	}
	zerotier_lifecycle_lock_execute "$zt_lock_file" "$zt_wait_seconds" zerotier_lifecycle_locked_action "$zt_action"
}

case "${1:-}" in
start|stop|restart)
	zerotier_lifecycle_lock_run "$1" 10
	;;
*)
	echo "check"
	#exit 0
	;;
esac