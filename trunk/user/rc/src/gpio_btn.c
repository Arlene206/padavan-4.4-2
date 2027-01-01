#include <sys/socket.h>
#include <linux/types.h>
#include <linux/netlink.h>

#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include <limits.h>
#include <time.h>

#include "rc.h"
#include "gpio_pins.h"
#include "gpio_btn_daemon_policy.h"
#include "service_start_status.h"
#include "detached_daemon_start_policy.h"
#include "gpio_btn_signal_policy.h"
#include "service_wait_policy.h"
#include "gpio_btn_timing_policy.h"
#include "gpio_btn_instance_lock_policy.h"
#include <gpioutils.h>

#define GPIO_BTN_INSTANCE_LOCK_FILE "/tmp/gpio_btn.lock"
#define GPIO_BTN_READY_LOCK_FILE "/tmp/gpio_btn.ready"

/* Keep both descriptors open for the detached daemon lifetime. */
static int gpio_btn_instance_lock_fd = -1;
static int gpio_btn_ready_lock_fd = -1;

#ifdef GPIO_BTN_DBG
#define btn_dbg(fmt, args...) logmessage("gpio_btn", fmt, ## args)
#else
#define btn_dbg(fmt, args...) do {} while(0)
#endif

#define UEVENT_MSG_LEN	2048

#define BTN_PRESSED		1
#define BTN_RELEASED	2

/* Receive timeout and held-button accounting use the same 100 ms quantum. */

static volatile sig_atomic_t running = 1;

typedef struct _btn_event
{
	char event;
	int btn_id;
} btn_event;

static struct btn_entrys_t
{
	const int btn_id;
	const char *btn_name;
	int count;
	int pressed;
	struct timespec pressed_at;
} btn_entrys[] = {
	{ BTN_RESET, "reset", 0, 0, {0, 0} },
	{ BTN_WPS, "wps", 0, 0, {0, 0} },
	{ BTN_FN1, "fn1", 0, 0, {0, 0} },
	{ BTN_FN2, "fn2", 0, 0, {0, 0} },
	{ 0, NULL, 0 },
};

int get_state_led_pwr(void)
{
	int i_led;

	if (nvram_get_int("front_led_pwr") == 0) {
		// POWER always OFF
		i_led = LED_ON;
	} else {
		// POWER always ON
		i_led = LED_OFF;
	}

	return i_led;
}

static int btn_name_to_id(const char* name)
{
	const struct btn_entrys_t *btn;

	if (name) {
		for (btn = &btn_entrys[0]; btn->btn_id; btn++)
			if (!strcmp(name, btn->btn_name))
				return btn->btn_id;
	}

	return 0;
}

static int btn_uevent_init(void)
{
	struct sockaddr_nl nls;
	struct timeval tv;
	int nlbufsize = 512 * 1024;
	int fd;

	tv.tv_sec = 0;
	tv.tv_usec = GPIO_BTN_HOLD_INTERVAL_US;

	memset(&nls, 0, sizeof(struct sockaddr_nl));
	nls.nl_family = AF_NETLINK;
	nls.nl_pid = getpid();
	nls.nl_groups = -1;

	if ((fd = socket(PF_NETLINK, SOCK_DGRAM | SOCK_CLOEXEC, NETLINK_KOBJECT_UEVENT)) == -1) {
		btn_dbg("Failed to open hotplug socket: %s\n", strerror(errno));
		exit(1);
	}
	if (bind(fd, (void *)&nls, sizeof(struct sockaddr_nl))) {
		btn_dbg("Failed to bind hotplug socket: %s\n", strerror(errno));
		exit(1);
	}

	/* The receive timeout drives the 100ms hold-duration update loop. */
	if (setsockopt(fd, SOL_SOCKET, SO_RCVBUFFORCE,
		&nlbufsize, sizeof(nlbufsize)) != 0) {
		/* SO_RCVBUF is unprivileged and still provides a useful burst queue. */
		if (setsockopt(fd, SOL_SOCKET, SO_RCVBUF,
			&nlbufsize, sizeof(nlbufsize)) != 0)
			logmessage("gpio_btn", "Failed to enlarge hotplug receive buffer: %s",
				strerror(errno));
	}
	if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) != 0) {
		int saved_errno = errno;
		logmessage("gpio_btn", "Failed to configure hotplug receive timeout: %s",
			strerror(saved_errno));
		close(fd);
		errno = saved_errno;
		
		exit(EXIT_FAILURE);
	}

	return fd;
}

static void nlmsg_handle(const char *msg, int len, btn_event *ev)
{
	int i = 0;
	int btn_id = 0;
	char parsed_event = 0;

	if (NULL == msg || NULL == ev || len <= 0)
		return;

	/* Uevents are NUL-delimited; validate the complete datagram before
	 * interpreting any field so truncated messages cannot read past len. */
	while (i < len) {
		const char *end = memchr(msg + i, '\0', (size_t)(len - i));
		if (NULL == end)
			return;
		i = (int)(end - msg) + 1;
	}

	i = 0;
	while (i < len) {
		const char *field = msg + i;
		const char *end = memchr(field, '\0', (size_t)(len - i));
		size_t field_len = (size_t)(end - field);
		const char *eq = memchr(field, '=', field_len);

		if (eq) {
			size_t name_len = (size_t)(eq - field);
			const char *value = eq + 1;

			if (name_len == sizeof("ACTION") - 1 &&
			    memcmp(field, "ACTION", sizeof("ACTION") - 1) == 0) {
				if (!strcmp(value, "pressed"))
					parsed_event = BTN_PRESSED;
				else if (!strcmp(value, "released"))
					parsed_event = BTN_RELEASED;
				else
					return;
			}
			if (parsed_event &&
			    name_len == sizeof("BUTTON") - 1 &&
			    memcmp(field, "BUTTON", sizeof("BUTTON") - 1) == 0) {
				btn_id = btn_name_to_id(value);
				if (btn_id) {
					ev->event = parsed_event;
					ev->btn_id = btn_id;
				}
				return;
			}
		}
		i = (int)(end - msg) + 1;
	}
}

static void sig_handle(int signum)
{
	running = 0;
}

static void btn_released_handle(int btn_id, int count)
{
	int reset_status;

	btn_dbg("released_handle: btn=0x%x, count=%d\n", btn_id, count);

	if (btn_id == BTN_RESET) {
		if (gpio_btn_reset_press_count(count)) {
			btn_dbg("perform RESET!!\n");
			LED_CONTROL(LED_PWR, LED_OFF);
			reset_status = btn_reset_action();
			if (reset_status != 0) {
				logmessage("gpio_btn",
					   "reset button factory reset failed; router remains running (status=%d)",
					   reset_status);
				LED_CONTROL(LED_PWR, get_state_led_pwr());
			}
		} else if (count > 0) {
			btn_dbg("RESET pressed time too short!\n");
			LED_CONTROL(LED_PWR, LED_ON);
		}
	} else {
		if (gpio_btn_long_press_count(count)) {
			btn_dbg("perform long event, btn=0x%x\n", btn_id);
			btn_event_long(btn_id);
		} else if (gpio_btn_short_press_count(count)) {
			btn_dbg("perform short event, btn=0x%x\n", btn_id);
			btn_event_short(btn_id);
		}
	}
}

static void btn_update_press_count(struct btn_entrys_t *btn)
{
	struct timespec now;
	long long sec, nsec;
	int count, pwr_led;

	if (!btn->pressed || clock_gettime(CLOCK_MONOTONIC, &now) < 0)
		return;
	sec = (long long)now.tv_sec - (long long)btn->pressed_at.tv_sec;
	nsec = (long long)now.tv_nsec - (long long)btn->pressed_at.tv_nsec;
	count = gpio_btn_elapsed_count(sec, nsec);
	if (count <= btn->count)
		return;
	btn->count = count;
	if (!(LED_PWR & search_gpio_led()))
		return;
	pwr_led = get_state_led_pwr();
	if ((btn->btn_id == BTN_RESET && gpio_btn_reset_press_count(count)) ||
	    (btn->btn_id != BTN_RESET && gpio_btn_long_press_count(count))) {
		btn_dbg("you can release btn now!\n");
		gpio_led_set(LED_PWR, (count % 2) ? !pwr_led : pwr_led);
	}
}

static void btn_hold_tick(void)
{
	struct btn_entrys_t *btn;
	for (btn = &btn_entrys[0]; btn->btn_id; btn++)
		btn_update_press_count(btn);
}

static void btn_ev_handle(btn_event *ev)
{
	struct btn_entrys_t *btn;
	int cnt;
	for (btn = &btn_entrys[0]; btn->btn_id; btn++) {
		if (ev->btn_id != btn->btn_id)
			continue;
		if (ev->event == BTN_PRESSED) {
			if (!btn->pressed) {
				if (clock_gettime(CLOCK_MONOTONIC, &btn->pressed_at) < 0) {
					btn_dbg("failed to read monotonic clock: %s\n", strerror(errno));
				} else {
					btn->pressed = 1;
					btn->count = gpio_btn_elapsed_count(0, 0);
					if (btn->btn_id == BTN_RESET && (LED_PWR & search_gpio_led()))
						gpio_led_set(LED_PWR, get_state_led_pwr());
				}
			}
		} else if (ev->event == BTN_RELEASED) {
			if (btn->pressed) {
				btn_update_press_count(btn);
				cnt = btn->count;
				btn->pressed = 0;
				btn->count = 0;
				btn_released_handle(btn->btn_id, cnt);
			}
			ev->event = 0;
			ev->btn_id = 0;
		}
		break;
	}
}
static enum process_presence
gpio_btn_process_presence(int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence presence;

	presence = process_inventory_scan("gpio_btn", &snapshot);
	if (scan_error)
		*scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	return presence;
}

static int
gpio_btn_service_wait(void *context, unsigned int seconds);

static enum process_presence
gpio_btn_start_rollback_scan(void *context, int *scan_error)
{
	if (!context || strcmp((const char *)context, "gpio_btn") != 0) {
		if (scan_error)
			*scan_error = EINVAL;
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	return gpio_btn_process_presence(scan_error);
}

static int
gpio_btn_start_rollback_stop(void *context)
{
	char *service_names[] = { "gpio_btn", NULL };

	if (!context || strcmp((const char *)context, "gpio_btn") != 0) {
		errno = EINVAL;
		return EINVAL;
	}
	return kill_services(service_names, 3, 1);
}

static int
gpio_btn_start_failure_recover(int failure_status, int failure_errno)
{
	int stop_status = 0;
	int scan_error = 0;
	int saved_errno;
	int result;
	enum process_presence final_state = PROCESS_PRESENCE_UNKNOWN;

	if (failure_status == 0)
		failure_status = -1;
	if (failure_errno <= 0)
		failure_errno = failure_status > 0 ? failure_status : EIO;
	result = detached_daemon_start_rollback_with_grace_ops(
		failure_status, failure_errno, gpio_btn_start_rollback_stop,
		gpio_btn_start_rollback_scan, gpio_btn_service_wait,
		(void *)"gpio_btn", PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS,
		3U, &stop_status, &final_state, &scan_error);
	saved_errno = errno;
	if (final_state == PROCESS_PRESENCE_ABSENT && stop_status == 0) {
		logmessage("gpio_btn",
			   "startup rollback confirmed button daemon absent (stop_status=%d)",
			   stop_status);
	} else {
		logmessage("gpio_btn",
			   "startup rollback incomplete (primary_status=%d, stop_status=%d, process_state=%d, scan_error=%d)",
			   failure_status, stop_status, final_state, scan_error);
	}
	errno = saved_errno;
	return result;
}

static int
gpio_btn_service_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static int
gpio_btn_startup_wait(void)
{
	return gpio_btn_start_wait_status_with(
		gpio_btn_service_wait, NULL, 1U);
}

/*
 * The daemon acquires this lock only after its netlink socket is initialized.
 * A process-table sighting without the lock is startup-in-progress, not ready.
 */
static int
gpio_btn_wait_for_ready(int wait_for_startup)
{
	int attempt, scan_error, ready, status;
	enum process_presence presence;

	for (attempt = 0; attempt < GPIO_BTN_START_WAIT_ATTEMPTS; attempt++) {
		presence = gpio_btn_process_presence(&scan_error);
		if (presence == PROCESS_PRESENCE_UNKNOWN) {
			status = scan_error > 0 ? scan_error : EIO;
			if (!gpio_btn_start_scan_retryable_unknown(presence, scan_error)) {
				errno = status;
				return status;
			}
		} else {
			errno = 0;
			status = gpio_btn_instance_lock_probe(
				GPIO_BTN_READY_LOCK_FILE, &ready);
			if (status != 0) {
				if (errno <= 0)
					errno = status;
				return status;
			}
			status = gpio_btn_start_readiness_status(
				0, presence, ready);
			if (status == 0) {
				errno = 0;
				return 0;
			}
			if (status != EAGAIN &&
			    !(wait_for_startup && status == ESRCH)) {
				errno = status;
				return status;
			}
		}
		if (attempt + 1 < GPIO_BTN_START_WAIT_ATTEMPTS) {
			status = gpio_btn_startup_wait();
			if (status != 0) {
				if (errno <= 0)
					errno = status;
				return status;
			}
		}
	}
	errno = ETIMEDOUT;
	return ETIMEDOUT;
}

int start_gpio_btn(void)
{
	int launch_status;
	int status;
	int preflight_attempt;
	int retry_scan;
	int scan_error;
	int start_errno;
	int launch_errno;
	enum process_presence presence;

	for (preflight_attempt = 0;
	     preflight_attempt < GPIO_BTN_START_WAIT_ATTEMPTS;
	     preflight_attempt++) {
		presence = gpio_btn_process_presence(&scan_error);
		status = gpio_btn_start_preflight_scan_status(
			presence, scan_error, (unsigned int)preflight_attempt,
			GPIO_BTN_START_WAIT_ATTEMPTS, &retry_scan);
		if (presence == PROCESS_PRESENCE_RUNNING) {
			status = gpio_btn_wait_for_ready(0);
			if (status != 0) {
				logmessage("gpio_btn",
					   "Cannot verify running button daemon readiness (status=%d)",
					   status);
				errno = status;
			}
			return status;
		}
		if (presence == PROCESS_PRESENCE_ABSENT)
			break;
		if (presence != PROCESS_PRESENCE_UNKNOWN) {
			status = gpio_btn_start_policy_status(0, presence);
			errno = status;
			logmessage("gpio_btn",
				   "Invalid button daemon inventory state (status=%d)",
				   status);
			return status;
		}
		if (!retry_scan) {
			if (status == ETIMEDOUT) {
				logmessage("gpio_btn",
					   "Transient process identity races exhausted preflight checks");
			} else {
				logmessage("gpio_btn",
					   "Cannot verify button daemon state; refusing duplicate launch (status=%d)",
					   status);
			}
			return status;
		}
		status = gpio_btn_startup_wait();
		if (status != 0) {
			logmessage("gpio_btn",
				   "Cannot complete button daemon preflight retry wait (status=%d)",
				   status);
			return status;
		}
	}

	errno = 0;
	launch_status = eval("/sbin/gpio_btn");
	launch_errno = errno;
	if (launch_status != 0) {
		start_errno = rc_service_eval_failure_errno(launch_status, launch_errno);
		status = gpio_btn_start_policy_status(start_errno,
					      PROCESS_PRESENCE_UNKNOWN);
		status = gpio_btn_start_failure_recover(status, start_errno);
		status = gpio_btn_start_failure_status(status, start_errno);
		logmessage("gpio_btn", "Failed to launch button service (status=%d)", status);
		return status;
	}

	/* eval() waits for the daemonizing launcher, not the detached child. */
	status = gpio_btn_wait_for_ready(1);
	if (status != 0) {
		start_errno = errno > 0 ? errno : status;
		status = gpio_btn_start_failure_recover(status, start_errno);
		logmessage("gpio_btn", "Button daemon did not publish readiness (status=%d)",
			   status);
		errno = status;
		return status;
	}
	return 0;
}


static int
gpio_btn_signal_setup_operation(void *context,
				enum gpio_btn_signal_setup_step step)
{
	struct sigaction *sa = (struct sigaction *)context;

	if (!sa) {
		errno = EINVAL;
		return -1;
	}
	switch (step) {
	case GPIO_BTN_SIGNAL_SETUP_MASK:
		return sigemptyset(&sa->sa_mask);
	case GPIO_BTN_SIGNAL_SETUP_TERM:
		return sigaction(SIGTERM, sa, NULL);
	case GPIO_BTN_SIGNAL_SETUP_INT:
		return sigaction(SIGINT, sa, NULL);
	default:
		errno = EINVAL;
		return -1;
	}
}

int btn_main(int argc, char *argv[])
{
	char buf[UEVENT_MSG_LEN] = {0};
	int msglen = 0;
	int fd;
	int exit_status = EXIT_SUCCESS;
	int signal_status;
	int instance_lock_status;
	btn_event btn_ev;
	struct sigaction sa;
	pid_t pid;

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = sig_handle;
	signal_status = gpio_btn_signal_setup_status_with(
		gpio_btn_signal_setup_operation, &sa);
	if (signal_status != 0) {
		logmessage("gpio_btn",
			   "Failed to install termination signal handlers (status=%d)",
			   signal_status);
		return EXIT_FAILURE;
	}

	if (daemon(0, 0) < 0) {
		perror("daemon");
		exit(errno);
	}

	pid = getpid();

	/*
	 * Process inventory is only a snapshot: concurrent RC notifications can
	 * both observe ABSENT and launch a detached daemon. Serialize the event-
	 * loop owner before opening another kernel button-event subscriber.
	 */
	instance_lock_status = gpio_btn_instance_lock_acquire(
		GPIO_BTN_INSTANCE_LOCK_FILE, &gpio_btn_instance_lock_fd);
	if (instance_lock_status != 0) {
		if (instance_lock_status == EWOULDBLOCK ||
		    instance_lock_status == EAGAIN) {
			logmessage("gpio_btn",
				   "Another button daemon owns the singleton lock; ignoring duplicate startup");
			return EXIT_SUCCESS;
		}
		logmessage("gpio_btn",
			   "Cannot acquire button daemon singleton lock (status=%d)",
			   instance_lock_status);
		errno = instance_lock_status;
		return EXIT_FAILURE;
	}

	/* never invoke oom killer */
	oom_score_adjust(pid, OOM_SCORE_ADJ_MIN);

	fd = btn_uevent_init();

	/*
	 * Publish readiness only after successful netlink subscriber setup.
	 * The caller verifies lock ownership instead of inferring readiness from procfs.
	 */
	/* Initialize event state before publishing readiness to the caller. */
	memset(&btn_ev, 0, sizeof(btn_ev));

	instance_lock_status = gpio_btn_instance_lock_acquire(
		GPIO_BTN_READY_LOCK_FILE, &gpio_btn_ready_lock_fd);
	if (instance_lock_status != 0) {
		logmessage("gpio_btn",
			   "Cannot publish button daemon readiness (status=%d)",
			   instance_lock_status);
		close(fd);
		errno = instance_lock_status;
		return EXIT_FAILURE;
	}

	logmessage("gpio_btn", "service started.");

	while (running)
	{
		msglen = recv(fd, buf, sizeof(buf), 0);

		if (msglen > 0) {
			memset(&btn_ev, 0, sizeof(btn_ev));
			nlmsg_handle(buf, msglen, &btn_ev);
		} else if (msglen < 0 && errno != EINTR &&
			   errno != EAGAIN && errno != EWOULDBLOCK) {
			logmessage("gpio_btn", "Failed to receive hotplug event: %s", strerror(errno));
			exit_status = EXIT_FAILURE;
			break;
		}

		if (btn_ev.btn_id && btn_ev.event) {
			//btn_dbg("btn_ev: btn=0x%x, event=%d\n", btn_ev.btn_id, btn_ev.event);
			btn_ev_handle(&btn_ev);
		}
		btn_hold_tick();
	}

	close(fd);

	return exit_status;
}
