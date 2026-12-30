/*
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/stat.h>
#include <unistd.h>

#include "rc.h"
#include "service_start_status.h"
#include "rc_io_retry_policy.h"
#include "eapol_config_policy.h"
#include "eapol_config_backup_policy.h"
#include "eapol_start_policy.h"
#include "auth_kabinet_restart_policy.h"
#include "wan_nvram_status_policy.h"

int stop_auth_kabinet(void)
{
	char *svcs[] = { "lanauth", NULL };
	return kill_services(svcs, 3, 1);
}

static int
auth_kabinet_nvram_transaction_begin(void *context)
{
	int status;

	if (!context)
		return EINVAL;
	errno = 0;
	status = nvram_transaction_begin((struct nvram_transaction *)context);
	return status == 0 ? 0 : (errno > 0 ? errno : EIO);
}

static int
auth_kabinet_nvram_get(void *context, const char *name, char **value)
{
	if (!context) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_get((struct nvram_transaction *)context,
				     name, value);
}

static int
auth_kabinet_read_value(void *context, const char *name,
			char *value, size_t value_size)
{
	return rc_wan_nvram_copy_value(auth_kabinet_nvram_get, context,
				       name, value, value_size);
}

static int
auth_kabinet_nvram_transaction_end(void *context)
{
	int status;

	if (!context)
		return EINVAL;
	errno = 0;
	status = nvram_transaction_end((struct nvram_transaction *)context);
	return status == 0 ? 0 : (errno > 0 ? errno : EIO);
}

static int
auth_eapol_nvram_transaction_begin(void *context)
{
	if (!context) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_begin((struct nvram_transaction *)context);
}

static int
auth_eapol_nvram_transaction_end(void *context)
{
	if (!context) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_end((struct nvram_transaction *)context);
}


static int
auth_kabinet_validate_gateway(void *context, const char *gateway)
{
	(void)context;
	/* Empty retains lanauth's historical 10.0.0.1 default. A malformed,
	 * non-empty value must not silently redirect authentication there. */
	if (!gateway)
		return EINVAL;
	if (gateway[0] != '\0' && !is_valid_ipv4(gateway))
		return EINVAL;
	return 0;
}

static int
auth_kabinet_stop_service(void *context)
{
	(void)context;
	return stop_auth_kabinet();
}

#define AUTH_KABINET_LEGACY_PASSWORD_LENGTH 20

static int
auth_kabinet_write_password_file(const char *password,
                                 char *credential_path,
                                 size_t credential_path_size)
{
    char temporary_path[] = "/tmp/.lanauth-password.XXXXXX";
    size_t password_length, written;
    unsigned int interruptions = 0;
    ssize_t count;
    int fd = -1;
    int saved_errno;

    if (!password || !credential_path || credential_path_size == 0) {
        errno = EINVAL;
        return EINVAL;
    }
    credential_path[0] = '\0';
    password_length = strnlen(password, AUTH_KABINET_LEGACY_PASSWORD_LENGTH);
    if (password_length == 0)
        return EINVAL;
    if (strlen(temporary_path) + 1 > credential_path_size)
        return ENAMETOOLONG;

    fd = mkstemp(temporary_path);
    if (fd < 0)
        return errno ? errno : EIO;
    if (fchmod(fd, S_IRUSR | S_IWUSR) != 0)
        goto failed;

    written = 0;
    while (written < password_length) {
        count = write(fd, password + written, password_length - written);
        if (count < 0 && rc_io_retry_on_eintr(errno, &interruptions))
            continue;
        if (count <= 0) {
            if (count == 0)
                errno = EIO;
            goto failed;
        }
        rc_io_retry_progress(&interruptions);
        written += (size_t)count;
    }
    if (fsync(fd) != 0)
        goto failed;
    if (close(fd) != 0) {
        fd = -1;
        goto failed;
    }
    fd = -1;
    strcpy(credential_path, temporary_path);
    return 0;

failed:
    saved_errno = errno ? errno : EIO;
    if (fd >= 0)
        (void)close(fd);
    (void)unlink(temporary_path);
    credential_path[0] = '\0';
    errno = saved_errno;
    return saved_errno;
}

static int
auth_kabinet_start_service(void *context, const char *gateway,
			  const char *password)
{
	char credential_path[128];
	int status, ret, launch_errno, launch_error, cleanup_errno;

	(void)context;
	status = auth_kabinet_write_password_file(
		password, credential_path, sizeof(credential_path));
	if (status != 0)
		return status;

	errno = 0;
	if (is_valid_ipv4(gateway))
		ret = eval("/usr/sbin/lanauth", "-s", gateway,
			   "-f", credential_path);
	else
		ret = eval("/usr/sbin/lanauth", "-f", credential_path);
	launch_errno = errno;

	if (ret != 0) {
		launch_error = rc_service_eval_failure_errno(ret, launch_errno);
		if (unlink(credential_path) != 0 && errno != ENOENT) {
			cleanup_errno = errno;
			logmessage("lanauth",
				   "cannot remove unused private credential file (errno=%d)",
				   cleanup_errno);
		}
		memset(credential_path, 0, sizeof(credential_path));
		errno = launch_error;
		return launch_error;
	}
	memset(credential_path, 0, sizeof(credential_path));
	return 0;
}

int start_auth_kabinet(void)
{
	int ret;
	struct nvram_transaction transaction;
	enum auth_kabinet_restart_stage failure_stage;
	char gateip[32], passwd[2048];

	ret = auth_kabinet_restart_with_ops(
		auth_kabinet_nvram_transaction_begin,
		auth_kabinet_read_value, auth_kabinet_validate_gateway,
		auth_kabinet_nvram_transaction_end,
		auth_kabinet_stop_service, auth_kabinet_start_service,
		&transaction, gateip, sizeof(gateip), passwd, sizeof(passwd),
		&failure_stage);
	if (ret != 0) {
		switch (failure_stage) {
		case AUTH_KABINET_RESTART_STAGE_READ_TRANSACTION:
			logmessage("lanauth",
				   "cannot snapshot authentication configuration; preserving current daemon (status=%d)",
				   ret);
			break;
		case AUTH_KABINET_RESTART_STAGE_READ_GATEWAY:
			logmessage("lanauth",
				   "cannot read authentication gateway; preserving current daemon (status=%d)",
				   ret);
			break;
		case AUTH_KABINET_RESTART_STAGE_READ_PASSWORD:
			logmessage("lanauth",
				   "cannot read authentication password; preserving current daemon (status=%d)",
				   ret);
			break;
		case AUTH_KABINET_RESTART_STAGE_STOP:
			logmessage("lanauth",
				   "authentication restart aborted because the previous daemon did not stop (status=%d)",
				   ret);
			break;
		case AUTH_KABINET_RESTART_STAGE_EMPTY_PASSWORD:
			logmessage("lanauth", "password is empty, unable to start!");
			break;
		case AUTH_KABINET_RESTART_STAGE_START:
			logmessage("lanauth",
				   "authentication daemon failed to start (status=%d)", ret);
			break;
		default:
			logmessage("lanauth",
				   "authentication restart failed before daemon launch (status=%d)",
				   ret);
			break;
		}
		return ret;
	}

	logmessage("lanauth", "start authentication...");
	return 0;
}

int stop_auth_eapol(void)
{
    char *svcs[] = { "wpa_cli", "wpa_supplicant", NULL };
    return kill_services(svcs, 3, 1);
}

static int
eapol_eval_argv(void *context)
{
    int launch_status, launch_errno;

    if (!context) {
        errno = EINVAL;
        return EINVAL;
    }

    errno = 0;
    launch_status = _eval((char **)context, NULL, 0, NULL);
    launch_errno = errno;
    errno = rc_service_eval_failure_errno(launch_status, launch_errno);
    return launch_status;
}

static int
eapol_stop_rollback(void *context)
{
    (void)context;
    return stop_auth_eapol();
}

static int
auth_eapol_restore_previous_config(const char *config_path,
                                   const char *backup_path,
                                   int had_previous_config,
                                   char **wpa_argv, char **cli_argv,
                                   int *supplicant_cleanup_status,
                                   int *cli_cleanup_status)
{
    int status;

    if (!supplicant_cleanup_status || !cli_cleanup_status) {
        errno = EINVAL;
        return EINVAL;
    }
    *supplicant_cleanup_status = 0;
    *cli_cleanup_status = 0;
    status = wpa_eapol_config_backup_restore(
        config_path, backup_path, had_previous_config);
    if (status != 0 || !had_previous_config)
        return status;

    return wpa_eapol_restore_service_pair(
        eapol_eval_argv, wpa_argv,
        eapol_eval_argv, cli_argv,
        eapol_stop_rollback,
        supplicant_cleanup_status, cli_cleanup_status);
}

static int
write_wpa_config_temp(const char *config_path, const char *eap_type,
                      const char *username, const char *password,
                      int eap_algo, char *temporary_path,
                      size_t temporary_path_size)
{
    FILE *fp = NULL;
    int fd = -1, length, saved_errno;
    int created = 0;

    if (!config_path || !*config_path || !eap_type || !username ||
        !password || !temporary_path || temporary_path_size == 0) {
        errno = EINVAL;
        return EINVAL;
    }
    temporary_path[0] = '\0';
    length = snprintf(temporary_path, temporary_path_size,
                      "%s.XXXXXX", config_path);
    if (length < 0)
        return errno ? errno : EIO;
    if ((size_t)length >= temporary_path_size) {
        errno = ENAMETOOLONG;
        return ENAMETOOLONG;
    }

    fd = mkstemp(temporary_path);
    if (fd < 0)
        return errno ? errno : EIO;
    created = 1;
    if (fchmod(fd, S_IRUSR | S_IWUSR) != 0)
        goto failed;

    fp = fdopen(fd, "w");
    if (!fp)
        goto failed;
    fd = -1;

    if (fprintf(fp,
                "ctrl_interface=/var/run/wpa_supplicant\n"
                "ap_scan=0\n"
                "fast_reauth=1\n"
                "network={\n"
                "\tkey_mgmt=IEEE8021X\n"
                "\teap=%s\n"
                "\tidentity=",
                eap_type) < 0)
        goto failed;
    if (wpa_eapol_config_write_quoted(fp, username) != 0)
        goto failed;
    if (fprintf(fp, "\n\tpassword=") < 0)
        goto failed;
    if (wpa_eapol_config_write_quoted(fp, password) != 0)
        goto failed;
    if (fputc('\n', fp) == EOF)
        goto failed;

#if defined(SUPPORT_PEAP_SSL)
    if (eap_algo == 5) {
        if (fprintf(fp,
                    "\tphase1=\"peaplabel=0\"\n"
                    "\tphase2=\"auth=MSCHAPV2\"\n") < 0)
            goto failed;
    } else if (eap_algo == 4 || eap_algo == 3 ||
               eap_algo == 2 || eap_algo == 1) {
        const char *phase2_auth = "MSCHAPV2";

        if (eap_algo == 1)
            phase2_auth = "PAP";
        else if (eap_algo == 2)
            phase2_auth = "CHAP";
        else if (eap_algo == 3)
            phase2_auth = "MSCHAP";
        if (fprintf(fp,
                    "\tanonymous_identity=\"anonymous\"\n"
                    "\tphase2=\"auth=%s\"\n", phase2_auth) < 0)
            goto failed;
    }
#else
    (void)eap_algo;
#endif

    if (fprintf(fp, "\teapol_flags=0\n}\n") < 0)
        goto failed;
    if (fflush(fp) != 0 || fsync(fileno(fp)) != 0)
        goto failed;
    if (fclose(fp) != 0) {
        fp = NULL;
        goto failed;
    }
    fp = NULL;
    return 0;

failed:
    saved_errno = errno ? errno : EIO;
    if (fp)
        (void)fclose(fp);
    else if (fd >= 0)
        (void)close(fd);
    if (created)
        (void)unlink(temporary_path);
    errno = saved_errno;
    return saved_errno;
}


static int
auth_eapol_read_config_snapshot(int unit, char *mode, size_t mode_size,
                                char *username, size_t username_size,
                                char *password, size_t password_size)
{
	struct nvram_transaction transaction;
	struct rc_wan_nvram_snapshot_field fields[3];
	char mode_name[64], username_name[64], password_name[64];
	int length;

	if (unit < 0 || !mode || mode_size == 0 ||
	    !username || username_size == 0 ||
	    !password || password_size == 0)
		return EINVAL;

	length = snprintf(mode_name, sizeof(mode_name), "wan%d_auth_mode", unit);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(mode_name))
		return ENAMETOOLONG;
	length = snprintf(username_name, sizeof(username_name),
			  "wan%d_auth_user", unit);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(username_name))
		return ENAMETOOLONG;
	length = snprintf(password_name, sizeof(password_name),
			  "wan%d_auth_pass", unit);
	if (length < 0)
		return errno ? errno : EIO;
	if ((size_t)length >= sizeof(password_name))
		return ENAMETOOLONG;

	fields[0].param_name = mode_name;
	fields[0].destination = mode;
	fields[0].destination_size = mode_size;
	fields[1].param_name = username_name;
	fields[1].destination = username;
	fields[1].destination_size = username_size;
	fields[2].param_name = password_name;
	fields[2].destination = password;
	fields[2].destination_size = password_size;

	return rc_wan_nvram_copy_snapshot(
		fields, 3, auth_eapol_nvram_transaction_begin,
		auth_kabinet_nvram_get, auth_eapol_nvram_transaction_end,
		&transaction);
}


int start_auth_eapol(char *ifname, int unit, int eap_algo)
{
    int ret, status, cleanup_status, restore_status;
    int restore_supplicant_cleanup_status, restore_cli_cleanup_status;
    int had_previous_config = 0, backup_status, backup_cleanup_status;
    int launch_errno, restore_errno;
    char auth_mode_text[16], auth_user[2048], auth_pass[2048];
    char *mode_end;
    long configured_mode;
    int configured_eap_algo;
    char wpa_conf_temp[128], wpa_conf_backup[160];
    const char *wpa_conf = "/etc/wpa_supplicant.conf";
    char *eap_type = "MD5";
    char *log_prefix = "EAPoL-MD5";
    char *wpa_argv[] = {"/usr/sbin/wpa_supplicant",
        "-B", "-W",
        "-D", "wired",
        "-i", ifname,
        "-c", (char *)wpa_conf,
        NULL
    };

    char *cli_argv[] = {"/usr/sbin/wpa_cli",
        "-B",
        "-i", ifname,
        "-a", SCRIPT_WPACLI_WAN,
        NULL
    };

    if (!ifname || !*ifname || unit < 0)
        return EINVAL;

    /*
     * Mode, identity and password must belong to one NVRAM generation. The
     * mode argument was selected earlier in WAN-up and may already be stale.
     */
    status = auth_eapol_read_config_snapshot(
        unit, auth_mode_text, sizeof(auth_mode_text),
        auth_user, sizeof(auth_user), auth_pass, sizeof(auth_pass));
    if (status != 0) {
        memset(auth_mode_text, 0, sizeof(auth_mode_text));
        memset(auth_user, 0, sizeof(auth_user));
        memset(auth_pass, 0, sizeof(auth_pass));
        logmessage("EAPoL",
                   "cannot snapshot WAN EAP mode and credentials; preserving current authentication (status=%d)",
                   status);
        return status;
    }

    errno = 0;
    configured_mode = strtol(auth_mode_text, &mode_end, 10);
    if (errno != 0 || mode_end == auth_mode_text || *mode_end != '\0' ||
        configured_mode < 2 || configured_mode > 7) {
        memset(auth_user, 0, sizeof(auth_user));
        memset(auth_pass, 0, sizeof(auth_pass));
        logmessage("EAPoL",
                   "invalid WAN EAP mode in credential snapshot; preserving current authentication");
        return EINVAL;
    }
    configured_eap_algo = (int)configured_mode - 2;
    if (configured_eap_algo != eap_algo)
        logmessage("EAPoL",
                   "WAN EAP mode changed during startup selection; using the transactional snapshot");
    eap_algo = configured_eap_algo;

#if defined(SUPPORT_PEAP_SSL)
    if (eap_algo == 5) {
        eap_type = "PEAP";
        log_prefix = "EAPoL-PEAP";
    } else if (eap_algo == 4 || eap_algo == 3 ||
               eap_algo == 2 || eap_algo == 1) {
        eap_type = "TTLS";
        log_prefix = "EAPoL-TTLS";
    }
#endif

    /* All three fields above were copied under one NVRAM transaction. */

    /*
     * Generate and sync a complete private file before stopping the current
     * daemons. Its same-directory temporary name makes the final rename
     * atomic and keeps readers from seeing a partial configuration.
     */
    status = write_wpa_config_temp(wpa_conf, eap_type, auth_user,
                                   auth_pass, eap_algo, wpa_conf_temp,
                                   sizeof(wpa_conf_temp));
    memset(auth_user, 0, sizeof(auth_user));
    memset(auth_pass, 0, sizeof(auth_pass));
    if (status != 0) {
        logmessage("EAPoL",
                   "cannot generate private WPA configuration (status=%d)",
                   status);
        return status;
    }

    backup_status = wpa_eapol_config_backup_create(
        wpa_conf, wpa_conf_backup, sizeof(wpa_conf_backup),
        &had_previous_config);
    if (backup_status != 0) {
        if (unlink(wpa_conf_temp) != 0 && errno != ENOENT)
            logmessage("EAPoL",
                       "cannot remove unused WPA configuration temporary file (errno=%d)",
                       errno);
        logmessage("EAPoL",
                   "cannot preserve previous WPA configuration; authentication restart aborted (status=%d)",
                   backup_status);
        return backup_status;
    }

    ret = stop_auth_eapol();
    if (ret != 0) {
        if (unlink(wpa_conf_temp) != 0 && errno != ENOENT)
            logmessage("EAPoL",
                       "cannot remove unused WPA configuration temporary file (errno=%d)",
                       errno);
        backup_cleanup_status = wpa_eapol_config_backup_discard(
            wpa_conf_backup, had_previous_config);
        if (backup_cleanup_status != 0)
            logmessage("EAPoL",
                       "cannot remove unused previous WPA configuration backup (status=%d)",
                       backup_cleanup_status);
        logmessage("EAPoL",
                   "authentication restart aborted because previous daemons did not stop (status=%d)",
                   ret);
        return ret;
    }

    if (rename(wpa_conf_temp, wpa_conf) != 0) {
        status = errno ? errno : EIO;
        (void)unlink(wpa_conf_temp);
        /*
         * rename() failed, so the previous private configuration remains at
         * wpa_conf. The backup is no longer needed; restart the old pair from
         * the still-published configuration.
         */
        backup_cleanup_status = wpa_eapol_config_backup_discard(
            wpa_conf_backup, had_previous_config);
        if (backup_cleanup_status != 0)
            logmessage("EAPoL",
                       "cannot remove unused previous WPA configuration backup (status=%d)",
                       backup_cleanup_status);
        restore_status = wpa_eapol_restore_service_pair(
            eapol_eval_argv, wpa_argv,
            eapol_eval_argv, cli_argv,
            eapol_stop_rollback,
            &restore_supplicant_cleanup_status,
            &restore_cli_cleanup_status);
        if (restore_status == 0) {
            logmessage("EAPoL",
                       "private WPA configuration publish failed (status=%d); previous authentication restored",
                       status);
        } else {
            logmessage("EAPoL",
                       "private WPA configuration publish failed (status=%d); previous authentication restore failed (status=%d, supplicant cleanup=%d, CLI cleanup=%d)",
                       status, restore_status,
                       restore_supplicant_cleanup_status,
                       restore_cli_cleanup_status);
        }
        errno = status;
        return status;
    }

    ret = wpa_eapol_start_with_rollback(
        eapol_eval_argv, eapol_stop_rollback, wpa_argv, &cleanup_status);
    if (ret != 0) {
        launch_errno = errno;
        logmessage("EAPoL",
                   "wpa_supplicant launch failed (status=%d)", ret);
        if (wpa_eapol_should_restore_previous_after_cleanup(cleanup_status)) {
            errno = 0;
            restore_status = auth_eapol_restore_previous_config(
                wpa_conf, wpa_conf_backup, had_previous_config,
                wpa_argv, cli_argv,
                &restore_supplicant_cleanup_status,
                &restore_cli_cleanup_status);
            restore_errno = errno;
        } else {
            restore_status = 0;
            restore_errno = 0;
            logmessage("EAPoL",
                       "new supplicant may still be running (cleanup=%d); previous configuration restore skipped; recovery backup retained at %s",
                       cleanup_status,
                       had_previous_config ? wpa_conf_backup :
                         "(no prior configuration; active config retained)");
        }
        if (restore_status != 0)
            logmessage("EAPoL",
                       "cannot restore previous EAP configuration/service pair (status=%d, supplicant cleanup=%d, CLI cleanup=%d)",
                       restore_status, restore_supplicant_cleanup_status,
                       restore_cli_cleanup_status);
        else if (cleanup_status == 0 && had_previous_config)
            logmessage("EAPoL",
                       "new supplicant launch failed; previous authentication restored");
        else if (cleanup_status == 0)
            logmessage("EAPoL",
                       "new supplicant launch failed; newly published configuration removed");
        ret = wpa_eapol_failed_start_result(ret, cleanup_status, restore_status);
        if (cleanup_status != 0)
            errno = cleanup_status > 0 ? cleanup_status : EIO;
        else if (restore_status != 0)
            errno = restore_errno > 0 ? restore_errno :
                    (restore_status > 0 ? restore_status : EIO);
        else
            errno = launch_errno;
        return ret;
    }

    logmessage(log_prefix, "Start authentication...");
    ret = wpa_eapol_start_with_rollback(
        eapol_eval_argv, eapol_stop_rollback, cli_argv, &cleanup_status);
    if (ret != 0) {
        launch_errno = errno;
        logmessage("EAPoL",
                   "wpa_cli event handler failed to start (status=%d)", ret);
        if (wpa_eapol_should_restore_previous_after_cleanup(cleanup_status)) {
            errno = 0;
            restore_status = auth_eapol_restore_previous_config(
                wpa_conf, wpa_conf_backup, had_previous_config,
                wpa_argv, cli_argv,
                &restore_supplicant_cleanup_status,
                &restore_cli_cleanup_status);
            restore_errno = errno;
        } else {
            restore_status = 0;
            restore_errno = 0;
            logmessage("EAPoL",
                       "new EAPoL process may still be running (cleanup=%d); previous configuration restore skipped; recovery backup retained at %s",
                       cleanup_status,
                       had_previous_config ? wpa_conf_backup :
                         "(no prior configuration; active config retained)");
        }
        if (restore_status != 0)
            logmessage("EAPoL",
                       "cannot restore previous EAP configuration/service pair (status=%d, supplicant cleanup=%d, CLI cleanup=%d)",
                       restore_status, restore_supplicant_cleanup_status,
                       restore_cli_cleanup_status);
        else if (cleanup_status == 0 && had_previous_config)
            logmessage("EAPoL",
                       "new CLI launch failed; previous authentication restored");
        else if (cleanup_status == 0)
            logmessage("EAPoL",
                       "new CLI launch failed; newly published configuration removed");
        ret = wpa_eapol_failed_start_result(ret, cleanup_status, restore_status);
        if (cleanup_status != 0)
            errno = cleanup_status > 0 ? cleanup_status : EIO;
        else if (restore_status != 0)
            errno = restore_errno > 0 ? restore_errno :
                    (restore_status > 0 ? restore_status : EIO);
        else
            errno = launch_errno;
    } else {
        backup_cleanup_status = wpa_eapol_config_backup_discard(
            wpa_conf_backup, had_previous_config);
        if (backup_cleanup_status != 0)
            logmessage("EAPoL",
                       "cannot remove previous WPA configuration backup after successful start (status=%d)",
                       backup_cleanup_status);
    }

    return ret;
}


int wpacli_main(int argc, char **argv)
{
	if (argc < 3)
		return EINVAL;

	if (!argv[1])
		return EINVAL;

	if (strcmp(argv[2], "EAP-SUCCESS") != 0)
		logmessage("EAPoL", "Authentication: %s", argv[2]);
#if 0
	/* disable DHCP lease force renew by issues with some ISP (lease losted after force renew) */
	else if (get_wan_proto(unit) == IPV4_WAN_PROTO_IPOE_DHCP)
	{
		/* Renew DHCP lease */
		doSystem("killall %s %s", "-SIGUSR1", "udhcpc");
	}
#endif

	return 0;
}

