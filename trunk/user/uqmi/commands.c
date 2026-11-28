#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <unistd.h>

#include <libubox/blobmsg.h>

#include "uqmi.h"
#include "commands.h"
#include "uqmi-status-file.h"
#include "uqmi-client-id-policy.h"

static struct blob_buf status;
static char uqmi_command_buffer[2048];

static void
uqmi_wipe_memory(void *memory, size_t length)
{
	volatile unsigned char *cursor = (volatile unsigned char *)memory;

	while (length-- > 0)
		*cursor++ = 0;
}

static void no_cb(struct qmi_dev *qmi, struct qmi_request *req, struct qmi_msg *msg)
{
}

static void cmd_version_cb(struct qmi_dev *qmi, struct qmi_request *req, struct qmi_msg *msg)
{
	struct qmi_ctl_get_version_info_response res;
	char name_buf[16];
	int i;

	if (qmi_parse_ctl_get_version_info_response(msg, &res) != 0) {
		req->ret = QMI_ERROR_INVALID_DATA;
		return;
	}
	for (i = 0; i < res.data.service_list_n; i++) {
		sprintf(name_buf, "service_%d", res.data.service_list[i].service);
		blobmsg_printf(&status, name_buf, "%d,%d",
			res.data.service_list[i].major_version,
			res.data.service_list[i].minor_version);
	}
}

static enum qmi_cmd_result
cmd_version_prepare(struct qmi_dev *qmi, struct qmi_request *req, struct qmi_msg *msg, char *arg)
{
	qmi_set_ctl_get_version_info_request(msg);
	return QMI_CMD_REQUEST;
}

#define cmd_get_client_id_cb no_cb
static enum qmi_cmd_result
cmd_get_client_id_prepare(struct qmi_dev *qmi, struct qmi_request *req, struct qmi_msg *msg, char *arg)
{
	int qmi_client_id, saved_errno;
	QmiService svc = qmi_service_get_by_name(arg);

	if (svc < 0) {
		fprintf(stderr, "Invalid service name '%s'\n", arg);
		return QMI_CMD_EXIT;
	}

	if (qmi_service_connect(qmi, svc, -1)) {
		fprintf(stderr, "Failed to connect to service\n");
		return QMI_CMD_EXIT;
	}

	qmi_client_id = qmi_service_get_client_id(qmi, svc);
	if (qmi_client_id < 0) {
		errno = EIO;
		qmi_service_release_client_id(qmi, svc);
		fprintf(stderr, "Failed to obtain a valid WDS client ID\n");
		return QMI_CMD_EXIT;
	}

	if (uqmi_status_file_write("/tmp/qmi-client-id",
				   (unsigned long)qmi_client_id) < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		/* get_client_id() marks the CID persistent; release it if its
		 * only recovery record could not be safely published. */
		qmi_service_release_client_id(qmi, svc);
		errno = saved_errno;
		fprintf(stderr, "Failed to publish WDS client ID: %s\n",
			strerror(saved_errno));
		return QMI_CMD_EXIT;
	}

	printf("%d\n", qmi_client_id);

	return QMI_CMD_DONE;
}

#define cmd_set_client_id_cb no_cb
static enum qmi_cmd_result
cmd_set_client_id_prepare(struct qmi_dev *qmi, struct qmi_request *req, struct qmi_msg *msg, char *arg)
{
	QmiService svc;
	int id;
	char *s;

	s = strchr(arg, ',');
	if (!s) {
		fprintf(stderr, "Invalid argument\n");
		return QMI_CMD_EXIT;
	}
	*s = 0;
	s++;

	if (uqmi_parse_client_id(s, &id) != 0) {
		fprintf(stderr, "Invalid client ID\n");
		return QMI_CMD_EXIT;
	}

	svc = qmi_service_get_by_name(arg);
	if (svc < 0) {
		fprintf(stderr, "Invalid service name '%s'\n", arg);
		return QMI_CMD_EXIT;
	}

	if (qmi_service_connect(qmi, svc, id)) {
		fprintf(stderr, "Failed to connect to service\n");
		return QMI_CMD_EXIT;
	}

	return QMI_CMD_DONE;
}

static int
qmi_get_array_idx(const char **array, int size, const char *str)
{
	int i;

	for (i = 0; i < size; i++) {
		if (!array[i])
			continue;

		if (!strcmp(array[i], str))
			return i;
	}

	return -1;
}

#define cmd_ctl_set_data_format_cb no_cb
static enum qmi_cmd_result
cmd_ctl_set_data_format_prepare(struct qmi_dev *qmi, struct qmi_request *req, struct qmi_msg *msg, char *arg)
{
	struct qmi_ctl_set_data_format_request sreq = {};
	const char *modes[] = {
		[QMI_CTL_DATA_LINK_PROTOCOL_802_3] = "802.3",
		[QMI_CTL_DATA_LINK_PROTOCOL_RAW_IP] = "raw-ip",
	};
	int mode = qmi_get_array_idx(modes, ARRAY_SIZE(modes), arg);

	if (mode < 0) {
		blobmsg_add_string(&status, "error", "Invalid mode (modes: 802.3, raw-ip)");
		return QMI_CMD_EXIT;
	}

	qmi_set_ctl_set_data_format_request(msg, &sreq);
	return QMI_CMD_DONE;
}

#include "commands-wds.c"
#include "commands-dms.c"
#include "commands-nas.c"
#include "commands-wms.c"

#define __uqmi_command(_name, _optname, _arg, _type) \
	[__UQMI_COMMAND_##_name] = { \
		.name = #_optname, \
		.type = _type, \
		.prepare = cmd_##_name##_prepare, \
		.cb = cmd_##_name##_cb, \
	}

const struct uqmi_cmd_handler uqmi_cmd_handler[__UQMI_COMMAND_LAST] = {
	__uqmi_commands
};
#undef __uqmi_command

static struct uqmi_cmd *cmds;
static int n_cmds;

static void *
uqmi_command_reallocate(void *memory, size_t size)
{
	return realloc(memory, size);
}

int
uqmi_add_command(char *arg, int cmd)
{
	int status;

	if (cmd < 0 || cmd >= __UQMI_COMMAND_LAST) {
		errno = EINVAL;
		return -1;
	}
	status = uqmi_cmd_queue_insert(&cmds, &n_cmds, n_cmds,
				       &uqmi_cmd_handler[cmd], arg,
				       uqmi_command_reallocate);
	if (status != 0) {
		errno = status;
		return -1;
	}
	return 0;
}

/*
 * Internal credential requests must precede user-supplied request commands.
 * Option handlers are run in a separate first phase by uqmi_run_commands().
 */
int
uqmi_add_command_before_requests(char *arg, int longidx)
{
	int insert_at = 0;
	int status;

	if (longidx < 0 || longidx >= __UQMI_COMMAND_LAST) {
		errno = EINVAL;
		return -1;
	}
	while (insert_at < n_cmds &&
	       cmds[insert_at].handler->type == CMD_TYPE_OPTION)
		insert_at++;

	status = uqmi_cmd_queue_insert(&cmds, &n_cmds, insert_at,
				       &uqmi_cmd_handler[longidx], arg,
				       uqmi_command_reallocate);
	if (status != 0) {
		errno = status;
		return -1;
	}
	return 0;
}

static void uqmi_print_result(struct blob_attr *data)
{
	struct blob_attr *cur;
	int rem;

	blob_for_each_attr(cur, data, rem) {
		switch (blobmsg_type(cur)) {
		case BLOBMSG_TYPE_STRING:
			printf("%s=%s\n", blobmsg_name(cur), (char *) blobmsg_data(cur));
			break;
		case BLOBMSG_TYPE_INT32:
			printf("%s=%d\n", blobmsg_name(cur), (int32_t) blobmsg_get_u32(cur));
			break;
		case BLOBMSG_TYPE_INT8:
			printf("%s=%s\n", blobmsg_name(cur), blobmsg_get_u8(cur) ? "true" : "false");
			break;
		}
	}
}

static bool __uqmi_run_commands(struct qmi_dev *qmi, bool option)
{
	static struct qmi_request req;
	int i;

	for (i = 0; i < n_cmds; i++) {
		enum qmi_cmd_result res;
		bool cmd_option = cmds[i].handler->type == CMD_TYPE_OPTION;
		bool do_break = false;

		if (cmd_option != option)
			continue;

		blob_buf_init(&status, 0);
		if (cmds[i].handler->type > QMI_SERVICE_CTL &&
		    qmi_service_connect(qmi, cmds[i].handler->type, -1)) {
			blobmsg_printf(&status, "error", "failed to connect to service");
			res = QMI_CMD_EXIT;
		} else {
			res = cmds[i].handler->prepare(qmi, &req, (void *) uqmi_command_buffer, cmds[i].arg);
		}

		if (res == QMI_CMD_REQUEST) {
			qmi_request_start(qmi, &req, (void *) uqmi_command_buffer, cmds[i].handler->cb);
			req.no_error_cb = true;
			if (qmi_request_wait(qmi, &req)) {
				blobmsg_add_string(&status, "error", qmi_get_error_str(req.ret));
				do_break = true;
			}
		} else if (res == QMI_CMD_EXIT) {
			do_break = true;
		}

		uqmi_print_result(status.head);
		if (do_break)
			return false;
	}
	return true;
}

bool uqmi_run_commands(struct qmi_dev *qmi)
{
	bool ret;

	ret = __uqmi_run_commands(qmi, true) &&
	      __uqmi_run_commands(qmi, false);

	uqmi_wds_clear_sensitive_options();
	uqmi_wipe_memory(uqmi_command_buffer, sizeof(uqmi_command_buffer));
	if (cmds)
		memset(cmds, 0, n_cmds * sizeof(*cmds));
	free(cmds);
	cmds = NULL;
	n_cmds = 0;

	return ret;
}
