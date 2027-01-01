#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "service_lifecycle_policy.h"

struct fake_service {
	const char *name;
	int present;
	int stop_on_term;
	int stop_on_kill;
	int term_signal_error;
	int disappear_on_term_signal;
	int notification_signal_error;
	int change_identity_after_notification;
	int initial_unknown;
	int scan_error;
	int unknown_after_term;
	int malformed_scan_after_term;
	int validate_unknown_after_term;
	int change_identity_after_term;
	int add_unexpected_after_first_scan;
	struct process_identity unexpected_identity;
	int disappear_on_validate;
	int validate_unknown_initial;
	int validate_error;
	const char *pidfile_path;
	int pidfile_present;
	int pidfile_unknown;
	int pidfile_error;
	int pidfile_change_identity_after_term;
	int pidfile_remove_on_term;
	unsigned int pidfile_reads;
	unsigned int pidfile_change_identity_after_reads;
	unsigned int pidfile_reappear_after_reads;
	unsigned int pidfile_replace_after_validations;
	unsigned int pidfile_unknown_after_validations;
	int pidfile_replacement_published;
	unsigned int publish_unexpected_after_validations;
	unsigned int sleeps;
	struct process_identity identity;
	struct process_identity pidfile_replacement_identity;
};

struct fake_context {
	struct fake_service *services;
	size_t service_count;
	int unrelated_pppd_present;
	struct process_identity unrelated_pppd_identity;
	unsigned int term_signals;
	unsigned int kill_signals;
	unsigned int notification_signals;
	int last_notification_signal;
	unsigned int total_sleeps;
	unsigned int scans;
	unsigned int validations;
	unsigned int scans_before_first_signal;
	int sleep_status;
	int sleep_error;
	int release_errno;
};

static struct fake_service *
fake_find(struct fake_context *context, const char *name)
{
	size_t i;
	for (i = 0; i < context->service_count; i++) {
		if (strcmp(context->services[i].name, name) == 0)
			return &context->services[i];
	}
	return NULL;
}

static void
fake_release(void *opaque, void *pointer)
{
	struct fake_context *context = (struct fake_context *)opaque;

	free(pointer);
	if (context->release_errno > 0)
		errno = context->release_errno;
}

static enum process_presence
fake_scan(void *opaque, const char *name, struct process_snapshot *snapshot)
{
	struct fake_context *context = (struct fake_context *)opaque;
	struct fake_service *service = fake_find(context, name);
	size_t count = 0;

	context->scans++;
	memset(snapshot, 0, sizeof(*snapshot));
	snapshot->release_items = fake_release;
	snapshot->release_context = context;
	if (!service) {
		snapshot->state = PROCESS_PRESENCE_UNKNOWN;
		snapshot->error = EIO;
		return snapshot->state;
	}
	if (service->initial_unknown && context->term_signals == 0) {
		snapshot->state = PROCESS_PRESENCE_UNKNOWN;
		snapshot->error = service->scan_error;
		return snapshot->state;
	}
	if (service->unknown_after_term && context->term_signals > 0) {
		snapshot->state = PROCESS_PRESENCE_UNKNOWN;
		snapshot->error = service->scan_error;
		return snapshot->state;
	}
	if (service->malformed_scan_after_term && context->term_signals > 0) {
		if (service->malformed_scan_after_term == 1) {
			/* RUNNING with no identities could falsely end the wait. */
			snapshot->state = PROCESS_PRESENCE_RUNNING;
			return snapshot->state;
		}
		if (service->malformed_scan_after_term == 2) {
			/* ABSENT cannot carry counted identities. */
			snapshot->items = (struct process_identity *)calloc(
				1, sizeof(*snapshot->items));
			assert(snapshot->items != NULL);
			snapshot->items[0] = service->identity;
			snapshot->count = 1;
			snapshot->state = PROCESS_PRESENCE_ABSENT;
			return snapshot->state;
		}
		if (service->malformed_scan_after_term == 3) {
			/* A non-empty RUNNING inventory must have an item array. */
			snapshot->count = 1;
			snapshot->state = PROCESS_PRESENCE_RUNNING;
			return snapshot->state;
		}
		if (service->malformed_scan_after_term == 4) {
			/* ABSENT cannot retain a stale, uncounted identity allocation. */
			snapshot->items = (struct process_identity *)calloc(
				1, sizeof(*snapshot->items));
			assert(snapshot->items != NULL);
			snapshot->state = PROCESS_PRESENCE_ABSENT;
			return snapshot->state;
		}
	}
	if (service->present)
		count++;
	if (service->add_unexpected_after_first_scan && context->scans > 1)
		count++;
	if (strcmp(name, "pppd") == 0 && context->unrelated_pppd_present)
		count++;
	if (count == 0) {
		snapshot->state = PROCESS_PRESENCE_ABSENT;
		return snapshot->state;
	}
	snapshot->items = (struct process_identity *)calloc(count,
							    sizeof(*snapshot->items));
	assert(snapshot->items != NULL);
	if (service->present) {
		snapshot->items[snapshot->count++] = service->identity;
		if (service->change_identity_after_term && context->term_signals > 0)
			snapshot->items[0].start_time++;
	}
	if (service->add_unexpected_after_first_scan && context->scans > 1)
		snapshot->items[snapshot->count++] = service->unexpected_identity;
	if (strcmp(name, "pppd") == 0 && context->unrelated_pppd_present)
		snapshot->items[snapshot->count++] = context->unrelated_pppd_identity;
	snapshot->state = PROCESS_PRESENCE_RUNNING;
	return snapshot->state;
}

static enum process_presence
fake_validate(void *opaque, const char *name,
		  const struct process_identity *identity)
{
	struct fake_context *context = (struct fake_context *)opaque;
	struct fake_service *service = fake_find(context, name);

	context->validations++;
	if (service && service->pidfile_replace_after_validations > 0 &&
	    context->validations >= service->pidfile_replace_after_validations) {
		service->pidfile_replacement_published = 1;
		service->identity = service->pidfile_replacement_identity;
	}
	if (service && service->publish_unexpected_after_validations > 0 &&
	    context->validations >= service->publish_unexpected_after_validations) {
		service->present = 0;
		service->add_unexpected_after_first_scan = 1;
		service->publish_unexpected_after_validations = 0;
	}
	if (!service)
		return PROCESS_PRESENCE_UNKNOWN;
	if (service->validate_unknown_initial && context->term_signals == 0) {
		if (service->validate_error > 0)
			errno = service->validate_error;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (service->validate_unknown_after_term && context->term_signals > 0) {
		if (service->validate_error > 0)
			errno = service->validate_error;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (service->disappear_on_validate) {
		service->present = 0;
		return PROCESS_PRESENCE_ABSENT;
	}
	if (!service->present)
		return PROCESS_PRESENCE_ABSENT;
	if (service->change_identity_after_term && context->term_signals > 0)
		return PROCESS_PRESENCE_ABSENT;
	if (identity->pid != service->identity.pid ||
	    identity->start_time != service->identity.start_time ||
	    identity->argv0_hash != service->identity.argv0_hash ||
	    identity->argv1_hash != service->identity.argv1_hash ||
	    identity->argv2_hash != service->identity.argv2_hash ||
	    identity->comm_truncated != service->identity.comm_truncated ||
	    strcmp(identity->comm, service->identity.comm) != 0)
		return PROCESS_PRESENCE_ABSENT;
	return PROCESS_PRESENCE_RUNNING;
}

static int
fake_signal(void *opaque, const struct process_identity *identity,
		int signal_number)
{
	struct fake_context *context = (struct fake_context *)opaque;
	size_t i;

	if (context->term_signals == 0)
		context->scans_before_first_signal = context->scans;
	for (i = 0; i < context->service_count; i++) {
		struct fake_service *service = &context->services[i];
		if (service->identity.pid != identity->pid)
			continue;
		if (signal_number == SIGTERM) {
			context->term_signals++;
			if (service->term_signal_error > 0) {
				if (service->disappear_on_term_signal)
					service->present = 0;
				errno = service->term_signal_error;
				return -1;
			}
			if (service->stop_on_term == 1)
				service->present = 0;
			if (service->pidfile_remove_on_term)
				service->pidfile_present = 0;
		} else if (signal_number == SIGKILL) {
			context->kill_signals++;
			if (service->stop_on_kill)
				service->present = 0;
		} else {
			context->notification_signals++;
			context->last_notification_signal = signal_number;
			if (service->notification_signal_error > 0) {
				if (service->change_identity_after_notification)
					service->identity.start_time++;
				errno = service->notification_signal_error;
				return -1;
			}
		}
		return 0;
	}
	return -1;
}

static int
fake_sleep(void *opaque, unsigned int seconds)
{
	struct fake_context *context = (struct fake_context *)opaque;
	size_t i;

	context->total_sleeps += seconds;
	for (i = 0; i < context->service_count; i++) {
		struct fake_service *service = &context->services[i];
		if (service->stop_on_term == 2 &&
		    context->total_sleeps >= 2)
			service->present = 0;
	}
	if (context->sleep_status != 0) {
		errno = context->sleep_error > 0 ? context->sleep_error : EIO;
		return context->sleep_status;
	}
	return 0;
}

static enum process_presence
fake_read_pidfile(void *opaque, const char *path, const char *name,
		  struct process_identity *identity)
{
	struct fake_context *context = (struct fake_context *)opaque;
	struct fake_service *service = fake_find(context, name);

	if (!service || !service->pidfile_path ||
	    strcmp(service->pidfile_path, path) != 0)
		return PROCESS_PRESENCE_UNKNOWN;
	service->pidfile_reads++;
	if (service->pidfile_unknown_after_validations > 0 &&
	    context->validations >= service->pidfile_unknown_after_validations) {
		if (service->pidfile_error > 0)
			errno = service->pidfile_error;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (service->pidfile_reappear_after_reads > 0 &&
	    service->pidfile_reads >= service->pidfile_reappear_after_reads) {
		service->identity = service->pidfile_replacement_identity;
		service->present = 1;
		service->pidfile_present = 1;
		service->pidfile_reappear_after_reads = 0;
	}
	if (service->pidfile_unknown) {
		if (service->pidfile_error > 0)
			errno = service->pidfile_error;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (!service->pidfile_present) {
		errno = ENOENT;
		return PROCESS_PRESENCE_ABSENT;
	}
	if (!service->present) {
		errno = ESRCH;
		return PROCESS_PRESENCE_ABSENT;
	}
	*identity = service->pidfile_replacement_published ?
		service->pidfile_replacement_identity : service->identity;
	if (service->pidfile_change_identity_after_term &&
	    context->term_signals > 0)
		identity->start_time++;
	if (service->pidfile_change_identity_after_reads > 0 &&
	    service->pidfile_reads >=
		service->pidfile_change_identity_after_reads)
		identity->start_time++;
	return PROCESS_PRESENCE_RUNNING;
}

static const struct service_lifecycle_ops fake_ops = {
	fake_scan, fake_validate, fake_signal, fake_sleep, fake_read_pidfile
};

static void
fake_setup(struct fake_context *context, struct fake_service *services,
	   size_t count)
{
	size_t i;

	memset(context, 0, sizeof(*context));
	context->services = services;
	context->service_count = count;
	for (i = 0; i < count; i++) {
		services[i].sleeps = 0;
		services[i].identity.pid = (pid_t)(100 + i);
		services[i].identity.start_time = 1000 + i;
		services[i].identity.argv0_hash = 11;
		services[i].identity.argv1_hash = 0;
		services[i].identity.comm_truncated = 0;
		strncpy(services[i].identity.comm, services[i].name,
			sizeof(services[i].identity.comm) - 1);
	}
}

static void
test_unknown_first_middle_last_sends_zero_signals(void)
{
	int unknown_index;

	for (unknown_index = 0; unknown_index < 3; unknown_index++) {
		struct fake_service services[3];
		struct fake_context context;
		char *names[] = { "svc-a", "svc-b", "svc-c", NULL };

		memset(services, 0, sizeof(services));
		services[0].name = "svc-a";
		services[1].name = "svc-b";
		services[2].name = "svc-c";
		services[0].present = services[1].present = services[2].present = 1;
		fake_setup(&context, services, 3);
		services[unknown_index].initial_unknown = 1;
		assert(service_lifecycle_stop(names, 2, 1, &fake_ops, &context) ==
		       SERVICE_LIFECYCLE_UNKNOWN);
		assert(context.term_signals == 0);
		assert(context.kill_signals == 0);
	}
}

static void
test_full_preflight_finishes_before_first_term(void)
{
	struct fake_service services[3];
	struct fake_context context;
	char *names[] = { "svc-a", "svc-b", "svc-c", NULL };

	memset(services, 0, sizeof(services));
	services[0].name = "svc-a";
	services[1].name = "svc-b";
	services[2].name = "svc-c";
	services[0].present = services[1].present = services[2].present = 1;
	services[0].stop_on_term = services[1].stop_on_term =
		services[2].stop_on_term = 1;
	fake_setup(&context, services, 3);
	assert(service_lifecycle_stop(names, 2, 1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_STOPPED);
	assert(context.scans_before_first_signal >= 6);
	assert(context.term_signals == 3);
	assert(context.kill_signals == 0);
}

static void
test_unknown_during_term_wait_blocks_kill_and_followup(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "pppd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "pppd";
	service.present = 1;
	service.unknown_after_term = 1;
	fake_setup(&context, &service, 1);
	assert(service_lifecycle_stop(names, 3, 1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_UNKNOWN);
	assert(context.term_signals == 1);
	assert(context.kill_signals == 0);
	assert(!service_lifecycle_allows_followup(SERVICE_LIFECYCLE_UNKNOWN));
}

static void
test_wait_rejects_inconsistent_process_snapshots(void)
{
	int malformed_kind;

	for (malformed_kind = 1; malformed_kind <= 4; malformed_kind++) {
		struct fake_service services[1];
		struct fake_context context;
		char *names[] = { "svc-a", NULL };

		memset(services, 0, sizeof(services));
		services[0].name = "svc-a";
		services[0].present = 1;
		services[0].malformed_scan_after_term = malformed_kind;
		fake_setup(&context, services, 1);

		errno = 0;
		assert(service_lifecycle_stop(names, 2, 1, &fake_ops, &context) ==
		       SERVICE_LIFECYCLE_UNKNOWN);
		assert(errno == EIO);
		assert(context.term_signals == 1);
		assert(context.kill_signals == 0);
		assert(context.total_sleeps == 0);
		assert(services[0].present == 1);
	}
}

static void
test_unknown_before_kill_blocks_kill(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "xl2tpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "xl2tpd";
	service.present = 1;
	service.validate_unknown_after_term = 1;
	fake_setup(&context, &service, 1);
	assert(service_lifecycle_stop(names, 1, 1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_UNKNOWN);
	assert(context.term_signals == 1);
	assert(context.kill_signals == 0);
}

static void
test_pid_start_time_change_blocks_escalation(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "pptpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "pptpd";
	service.present = 1;
	service.change_identity_after_term = 1;
	fake_setup(&context, &service, 1);
	errno = EINTR;
	assert(service_lifecycle_stop(names, 1, 1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_CHANGED);
	assert(errno == EAGAIN);
	assert(context.term_signals == 1);
	assert(context.kill_signals == 0);
}

static void
test_new_pid_during_preflight_is_eagain(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "dnsmasq", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "dnsmasq";
	service.present = 1;
	service.add_unexpected_after_first_scan = 1;
	fake_setup(&context, &service, 1);
	service.unexpected_identity = service.identity;
	service.unexpected_identity.pid = 200;
	service.unexpected_identity.start_time = 2000;
	errno = EINTR;
	assert(service_lifecycle_stop(names, 1, 1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_CHANGED);
	assert(errno == EAGAIN);
	assert(context.term_signals == 0 && context.kill_signals == 0);
}

static void
test_disappearance_before_signal_is_not_signalled(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "ntpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "ntpd";
	service.present = 1;
	service.disappear_on_validate = 1;
	fake_setup(&context, &service, 1);
	assert(service_lifecycle_stop(names, 2, 1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_STOPPED);
	assert(context.term_signals == 0 && context.kill_signals == 0);
}

static void
test_esrch_after_signal_race_is_confirmed_absent(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "ntpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "ntpd";
	service.present = 1;
	service.term_signal_error = ESRCH;
	service.disappear_on_term_signal = 1;
	fake_setup(&context, &service, 1);

	errno = 0;
	assert(service_lifecycle_stop(names, 2, 1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_STOPPED);
	assert(context.term_signals == 1 && context.kill_signals == 0);
	assert(context.total_sleeps == 0);
	assert(service.present == 0);
}

static void
test_esrch_without_confirmed_exit_remains_failure(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "ntpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "ntpd";
	service.present = 1;
	service.term_signal_error = ESRCH;
	fake_setup(&context, &service, 1);

	errno = 0;
	assert(service_lifecycle_stop(names, 2, 1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_FAILED);
	assert(errno == ESRCH);
	assert(context.term_signals == 1 && context.kill_signals == 0);
	assert(context.total_sleeps == 0);
	assert(service.present == 1);
}

static void
test_esrch_after_signal_race_accepts_replacement_generation(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "ntpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "ntpd";
	service.present = 1;
	service.term_signal_error = ESRCH;
	service.change_identity_after_term = 1;
	fake_setup(&context, &service, 1);

	errno = 0;
	assert(service_lifecycle_stop(names, 2, 1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_CHANGED);
	assert(errno == EAGAIN);
	assert(context.term_signals == 1 && context.kill_signals == 0);
	assert(context.total_sleeps == 0);
	/* A different PID generation must never be signalled as the old target. */
	assert(service.present == 1);
}

static void
test_esrch_recheck_unknown_preserves_identity_error(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "ntpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "ntpd";
	service.present = 1;
	service.term_signal_error = ESRCH;
	service.validate_unknown_after_term = 1;
	service.validate_error = EACCES;
	fake_setup(&context, &service, 1);

	errno = 0;
	assert(service_lifecycle_stop(names, 2, 1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_UNKNOWN);
	assert(errno == EACCES);
	assert(context.term_signals == 1 && context.kill_signals == 0);
	assert(context.total_sleeps == 0);
	assert(service.present == 1);
}

static void
test_esrch_pidfile_target_confirms_process_exit(void)
{
	struct fake_service service;
	struct fake_context context;
	struct service_lifecycle_target target;

	memset(&service, 0, sizeof(service));
	service.name = "pppd";
	service.present = 1;
	service.pidfile_path = "/var/run/ppp10.pid";
	service.pidfile_present = 1;
	service.term_signal_error = ESRCH;
	service.disappear_on_term_signal = 1;
	fake_setup(&context, &service, 1);
	memset(&target, 0, sizeof(target));
	target.name = service.name;
	target.pidfile = service.pidfile_path;

	errno = 0;
	assert(service_lifecycle_stop_targets(&target, 1, &fake_ops, &context,
					      2, 0) == SERVICE_LIFECYCLE_STOPPED);
	assert(errno == 0);
	assert(context.term_signals == 1 && context.kill_signals == 0);
	assert(context.total_sleeps == 0);
	assert(service.present == 0 && service.pidfile_present == 1);
	process_snapshot_release(&target.initial);
}

static void
test_esrch_pidfile_recheck_rejects_replacement_generation(void)
{
	struct fake_service service;
	struct fake_context context;
	struct service_lifecycle_target target;

	memset(&service, 0, sizeof(service));
	service.name = "pppd";
	service.present = 1;
	service.pidfile_path = "/var/run/ppp10.pid";
	service.pidfile_present = 1;
	service.term_signal_error = ESRCH;
	service.disappear_on_term_signal = 1;
	fake_setup(&context, &service, 1);
	service.pidfile_reappear_after_reads = 7;
	service.pidfile_replacement_identity = service.identity;
	service.pidfile_replacement_identity.pid += 1000;
	service.pidfile_replacement_identity.start_time += 10000;
	memset(&target, 0, sizeof(target));
	target.name = service.name;
	target.pidfile = service.pidfile_path;

	errno = 0;
	assert(service_lifecycle_stop_targets(&target, 1, &fake_ops, &context,
					      2, 0) == SERVICE_LIFECYCLE_UNKNOWN);
	assert(errno == EAGAIN);
	assert(context.term_signals == 1 && context.kill_signals == 0);
	assert(context.total_sleeps == 0);
	assert(service.present == 1 && service.pidfile_present == 1);
	assert(service.identity.pid == service.pidfile_replacement_identity.pid);
	process_snapshot_release(&target.initial);
}

static void
test_identity_unknown_in_preflight_sends_zero(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "dnsmasq", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "dnsmasq";
	service.present = 1;
	service.validate_unknown_initial = 1;
	fake_setup(&context, &service, 1);
	assert(service_lifecycle_stop(names, 2, 1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_UNKNOWN);
	assert(context.term_signals == 0 && context.kill_signals == 0);
}

static void
test_force_kill_revalidates_and_waits_for_exit(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "pppd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "pppd";
	service.present = 1;
	service.stop_on_kill = 1;
	fake_setup(&context, &service, 1);
	assert(service_lifecycle_stop(names, 2, 1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_STOPPED);
	assert(context.term_signals == 1 && context.kill_signals == 1);
	assert(context.validations >= 4);
}

static void
test_nonforced_timeout_blocks_followup(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "ntpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "ntpd";
	service.present = 1;
	fake_setup(&context, &service, 1);
	errno = EINTR;
	assert(service_lifecycle_stop(names, 1, 0, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_TIMEOUT);
	assert(errno == ETIMEDOUT);
	assert(context.kill_signals == 0);
	assert(!service_lifecycle_allows_followup(SERVICE_LIFECYCLE_TIMEOUT));
	assert(service_lifecycle_allows_followup(SERVICE_LIFECYCLE_STOPPED));
}

static void
test_sleep_failure_blocks_force_kill(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "inadyn", NULL };
	enum service_lifecycle_result result;

	memset(&service, 0, sizeof(service));
	service.name = "inadyn";
	service.present = 1;
	fake_setup(&context, &service, 1);
	context.sleep_status = -1;
	context.sleep_error = EINTR;

	errno = 0;
	result = service_lifecycle_stop(names, 2, 1, &fake_ops, &context);
	assert(result == SERVICE_LIFECYCLE_FAILED);
	assert(errno == EINTR);
	assert(context.term_signals == 1);
	assert(context.kill_signals == 0);
	assert(context.total_sleeps == 1);
	assert(!service_lifecycle_allows_followup(result));
}

static void
test_delayed_exit_and_empty_list(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "delayed", NULL };
	char *empty[] = { NULL };

	memset(&service, 0, sizeof(service));
	service.name = "delayed";
	service.present = 1;
	service.stop_on_term = 2;
	fake_setup(&context, &service, 1);
	assert(service_lifecycle_stop(names, 3, 1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_STOPPED);
	assert(context.kill_signals == 0 && context.total_sleeps == 2);
	assert(service_lifecycle_stop(empty, 1, 1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_STOPPED);
}

static void
test_pidfile_scan_errno_is_consistent(void)
{
	struct fake_service service;
	struct fake_context context;
	struct service_lifecycle_target target;
	struct service_lifecycle_ops ops = fake_ops;
	struct process_snapshot snapshot;

	memset(&service, 0, sizeof(service));
	service.name = "ppp";
	service.pidfile_path = "/var/run/ppp10.pid";
	service.pidfile_unknown = 1;
	service.pidfile_error = EACCES;
	fake_setup(&context, &service, 1);
	memset(&target, 0, sizeof(target));
	target.name = service.name;
	target.pidfile = service.pidfile_path;

	errno = EBADF;
	assert(service_lifecycle_scan_target(&target, &ops, &context,
					     &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EACCES && errno == EACCES);
	process_snapshot_release(&snapshot);

	/* An UNKNOWN reader without errno is normalized to EIO in both places. */
	service.pidfile_error = 0;
	errno = EBADF;
	assert(service_lifecycle_scan_target(&target, &ops, &context,
					     &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EIO && errno == EIO);
	process_snapshot_release(&snapshot);

	/* Confirmed absence is a known state and must not leak ENOENT. */
	service.pidfile_unknown = 0;
	service.pidfile_present = 0;
	errno = EBADF;
	assert(service_lifecycle_scan_target(&target, &ops, &context,
					     &snapshot) == PROCESS_PRESENCE_ABSENT);
	assert(snapshot.count == 0 && errno == 0);
	process_snapshot_release(&snapshot);

	/* A missing PID-file reader is a configuration error, not stale errno. */
	ops.read_pidfile = NULL;
	errno = EBADF;
	assert(service_lifecycle_scan_target(&target, &ops, &context,
					     &snapshot) == PROCESS_PRESENCE_UNKNOWN);
	assert(snapshot.error == EINVAL && errno == EINVAL);
	process_snapshot_release(&snapshot);
}

static void
test_pidfile_unknown_blocks_entire_preflight(void)
{
	struct fake_service services[2];
	struct fake_context context;
	struct service_lifecycle_target targets[2];

	memset(services, 0, sizeof(services));
	services[0].name = "pptpd";
	services[0].present = 1;
	services[1].name = "pppd";
	services[1].present = 1;
	services[1].pidfile_path = "/var/run/ppp10.pid";
	services[1].pidfile_unknown = 1;
	fake_setup(&context, services, 2);
	memset(targets, 0, sizeof(targets));
	targets[0].name = "pptpd";
	targets[1].name = "pppd";
	targets[1].pidfile = services[1].pidfile_path;
	targets[1].force_only = 1;
	assert(service_lifecycle_stop_targets(targets, 2, &fake_ops, &context,
					      2, 1) == SERVICE_LIFECYCLE_UNKNOWN);
	assert(context.term_signals == 0);
	assert(context.kill_signals == 0);
	process_snapshot_release(&targets[0].initial);
	process_snapshot_release(&targets[1].initial);
}

static void
test_pidfile_replacement_before_signal_blocks_original_target(void)
{
	struct fake_service service;
	struct fake_context context;
	struct service_lifecycle_target target;

	memset(&service, 0, sizeof(service));
	service.name = "pppd";
	service.present = 1;
	service.pidfile_path = "/var/run/ppp10.pid";
	service.pidfile_present = 1;
	/* Two preflight reads see the original file; the next read sees a
	 * replacement generation before the first TERM can be delivered. */
	service.pidfile_change_identity_after_reads = 6;
	fake_setup(&context, &service, 1);
	memset(&target, 0, sizeof(target));
	target.name = "pppd";
	target.pidfile = service.pidfile_path;

	errno = 0;
	assert(service_lifecycle_stop_targets(&target, 1, &fake_ops, &context,
					      2, 0) == SERVICE_LIFECYCLE_UNKNOWN);
	assert(errno == EAGAIN);
	assert(service.pidfile_reads == 6);
	assert(context.term_signals == 0);
	assert(context.kill_signals == 0);
	process_snapshot_release(&target.initial);
}

static void
test_pidfile_replacement_during_validation_blocks_original_signal(void)
{
    struct fake_service service;
    struct fake_context context;
    struct service_lifecycle_target target;

    memset(&service, 0, sizeof(service));
    service.name = "pppd";
    service.present = 1;
    service.pidfile_path = "/var/run/ppp10.pid";
    service.pidfile_present = 1;
    fake_setup(&context, &service, 1);
    service.pidfile_replace_after_validations = 2;
    service.pidfile_replacement_identity = service.identity;
    service.pidfile_replacement_identity.pid += 1000;
    service.pidfile_replacement_identity.start_time += 10000;
    memset(&target, 0, sizeof(target));
    target.name = service.name;
    target.pidfile = service.pidfile_path;

    errno = 0;
    assert(service_lifecycle_stop_targets(&target, 1, &fake_ops, &context,
                                          2, 0) == SERVICE_LIFECYCLE_UNKNOWN);
    assert(errno == EAGAIN);
    assert(context.validations == 2);
    assert(service.pidfile_replacement_published == 1);
    assert(context.term_signals == 0);
    assert(context.kill_signals == 0);
    process_snapshot_release(&target.initial);
}


static void
test_pidfile_replacement_during_validation_blocks_notification(void)
{
    struct fake_service service;
    struct fake_context context;
    struct service_lifecycle_target target;

    memset(&service, 0, sizeof(service));
    service.name = "httpd";
    service.present = 1;
    service.pidfile_path = "/var/run/httpd.pid";
    service.pidfile_present = 1;
    fake_setup(&context, &service, 1);
    service.pidfile_replace_after_validations = 2;
    service.pidfile_replacement_identity = service.identity;
    service.pidfile_replacement_identity.pid += 1000;
    service.pidfile_replacement_identity.start_time += 10000;
    memset(&target, 0, sizeof(target));
    target.name = service.name;
    target.pidfile = service.pidfile_path;

    errno = 0;
    assert(service_lifecycle_notify_targets(&target, 1, &fake_ops, &context,
                                            SIGHUP) == SERVICE_LIFECYCLE_UNKNOWN);
    assert(errno == EAGAIN);
    assert(context.validations == 2);
    assert(service.pidfile_replacement_published == 1);
    assert(context.notification_signals == 0);
    assert(context.term_signals == 0 && context.kill_signals == 0);
    process_snapshot_release(&target.initial);
}


static void
test_pidfile_argv2_change_during_validation_blocks_notification(void)
{
	struct fake_service service;
	struct fake_context context;
	struct service_lifecycle_target target;

	memset(&service, 0, sizeof(service));
	service.name = "httpd";
	service.present = 1;
	service.pidfile_path = "/var/run/httpd.pid";
	service.pidfile_present = 1;
	fake_setup(&context, &service, 1);
	service.pidfile_replace_after_validations = 2;
	service.pidfile_replacement_identity = service.identity;
	service.pidfile_replacement_identity.argv2_hash++;
	memset(&target, 0, sizeof(target));
	target.name = service.name;
	target.pidfile = service.pidfile_path;

	errno = 0;
	assert(service_lifecycle_notify_targets(&target, 1, &fake_ops, &context,
						SIGHUP) == SERVICE_LIFECYCLE_UNKNOWN);
	assert(errno == EAGAIN);
	assert(context.validations == 2);
	assert(service.pidfile_replacement_published == 1);
	assert(service.identity.argv2_hash ==
	       service.pidfile_replacement_identity.argv2_hash);
	assert(context.notification_signals == 0);
	assert(context.term_signals == 0 && context.kill_signals == 0);
	process_snapshot_release(&target.initial);
}


static void
test_pidfile_post_validation_read_error_blocks_signal(void)
{
    struct fake_service service;
    struct fake_context context;
    struct service_lifecycle_target target;

    memset(&service, 0, sizeof(service));
    service.name = "pppd";
    service.present = 1;
    service.pidfile_path = "/var/run/ppp10.pid";
    service.pidfile_present = 1;
    service.pidfile_unknown_after_validations = 1;
    service.pidfile_error = EACCES;
    fake_setup(&context, &service, 1);
    memset(&target, 0, sizeof(target));
    target.name = service.name;
    target.pidfile = service.pidfile_path;

    errno = 0;
    assert(service_lifecycle_stop_targets(&target, 1, &fake_ops, &context,
                                          2, 0) == SERVICE_LIFECYCLE_UNKNOWN);
    assert(errno == EACCES);
    assert(context.validations == 1);
    assert(context.term_signals == 0);
    assert(context.kill_signals == 0);
    process_snapshot_release(&target.initial);
}


static void
test_pidfile_identity_change_blocks_escalation(void)
{
	struct fake_service services[2];
	struct fake_context context;
	struct service_lifecycle_target targets[2];

	memset(services, 0, sizeof(services));
	services[0].name = "pptpd";
	services[0].present = 1;
	services[1].name = "pppd";
	services[1].present = 1;
	services[1].pidfile_path = "/var/run/ppp10.pid";
	services[1].pidfile_present = 1;
	services[1].pidfile_change_identity_after_term = 1;
	fake_setup(&context, services, 2);
	memset(targets, 0, sizeof(targets));
	targets[0].name = "pptpd";
	targets[1].name = "pppd";
	targets[1].pidfile = services[1].pidfile_path;
	targets[1].force_only = 1;
	assert(service_lifecycle_stop_targets(targets, 2, &fake_ops, &context,
					      1, 1) == SERVICE_LIFECYCLE_CHANGED);
	assert(context.term_signals == 1);
	assert(context.kill_signals == 0);
	process_snapshot_release(&targets[0].initial);
	process_snapshot_release(&targets[1].initial);
}

static void
test_force_only_pidfile_target_skips_term_and_joins_kill(void)
{
	struct fake_service services[2];
	struct fake_context context;
	struct service_lifecycle_target targets[2];

	memset(services, 0, sizeof(services));
	services[0].name = "pptpd";
	services[0].present = 1;
	services[0].stop_on_kill = 1;
	services[1].name = "pppd";
	services[1].present = 1;
	services[1].stop_on_kill = 1;
	services[1].pidfile_path = "/var/run/ppp10.pid";
	services[1].pidfile_present = 1;
	fake_setup(&context, services, 2);
	memset(targets, 0, sizeof(targets));
	targets[0].name = "pptpd";
	targets[1].name = "pppd";
	targets[1].pidfile = services[1].pidfile_path;
	targets[1].force_only = 1;
	assert(service_lifecycle_stop_targets(targets, 2, &fake_ops, &context,
					      1, 1) == SERVICE_LIFECYCLE_STOPPED);
	assert(context.term_signals == 1);
	assert(context.kill_signals == 2);
	process_snapshot_release(&targets[0].initial);
	process_snapshot_release(&targets[1].initial);
}

static void
test_pidfile_wait_ignores_unselected_pppd_processes(void)
{
	struct fake_service services[2];
	struct fake_context context;
	struct service_lifecycle_target targets[2];

	memset(services, 0, sizeof(services));
	services[0].name = "pptpd";
	services[0].present = 1;
	services[0].stop_on_term = 1;
	services[1].name = "pppd";
	services[1].present = 1;
	services[1].stop_on_kill = 1;
	services[1].pidfile_path = "/var/run/ppp10.pid";
	services[1].pidfile_present = 1;
	fake_setup(&context, services, 2);
	context.unrelated_pppd_present = 1;
	context.unrelated_pppd_identity.pid = 900;
	context.unrelated_pppd_identity.start_time = 9000;
	context.unrelated_pppd_identity.argv0_hash = 11;
	context.unrelated_pppd_identity.argv1_hash = 0;
	context.unrelated_pppd_identity.comm_truncated = 0;
	strcpy(context.unrelated_pppd_identity.comm, "pppd");
	memset(targets, 0, sizeof(targets));
	targets[0].name = "pptpd";
	targets[1].name = "pppd";
	targets[1].pidfile = services[1].pidfile_path;
	targets[1].force_only = 1;

	assert(service_lifecycle_stop_targets(targets, 2, &fake_ops, &context,
					      1, 1) == SERVICE_LIFECYCLE_STOPPED);
	assert(context.term_signals == 1);
	assert(context.kill_signals == 1);
	assert(context.unrelated_pppd_present == 1);
	process_snapshot_release(&targets[0].initial);
	process_snapshot_release(&targets[1].initial);
}

static void
test_identity_bound_notification_preflights_all_targets(void)
{
	struct fake_service services[2];
	struct fake_context context;
	char *names[] = { "httpd", "miniupnpd", NULL };

	memset(services, 0, sizeof(services));
	services[0].name = "httpd";
	services[1].name = "miniupnpd";
	services[0].present = 1;
	services[1].present = 1;
	fake_setup(&context, services, 2);

	assert(service_lifecycle_notify(names, SIGUSR1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_STOPPED);
	assert(context.notification_signals == 2);
	assert(context.last_notification_signal == SIGUSR1);
	assert(context.scans_before_first_signal >= 4);
	assert(context.validations >= 4);
	assert(context.term_signals == 0 && context.kill_signals == 0);
}


static void
test_process_replacement_after_preflight_validation_blocks_notification(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "ntpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "ntpd";
	service.present = 1;
	fake_setup(&context, &service, 1);
	service.publish_unexpected_after_validations = 2;
	service.unexpected_identity = service.identity;
	service.unexpected_identity.pid += 1000;
	service.unexpected_identity.start_time += 10000;

	/*
	 * Preflight's second inventory sees the original process. The second
	 * identity validation then observes its exit while a new same-name PID
	 * appears, before signal_targets would otherwise skip the stale PID.
	 */
	errno = 0;
	assert(service_lifecycle_notify(names, SIGHUP, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_CHANGED);
	assert(errno == EAGAIN);
	assert(context.validations == 2);
	assert(context.notification_signals == 0);
	assert(context.term_signals == 0 && context.kill_signals == 0);
	assert(service.present == 0);
	assert(service.add_unexpected_after_first_scan == 1);
}


static void
test_process_replacement_after_probe_absence_validation_blocks_stop_success(void)
{
	struct fake_service service;
	struct fake_context context;
	struct service_lifecycle_target target;
	int any_running = 1;

	memset(&service, 0, sizeof(service));
	service.name = "ntpd";
	service.present = 1;
	fake_setup(&context, &service, 1);
	memset(&target, 0, sizeof(target));
	target.name = "ntpd";

	/* Capture and preflight the original PID before it exits. */
	assert(service_lifecycle_preflight(&target, 1, &fake_ops, &context, 1) ==
	       SERVICE_LIFECYCLE_STOPPED);
	assert(context.validations == 1);

	/*
	 * The probe's first scan is now empty. Its subsequent exact-PID validation
	 * observes A absent while the fake publishes same-name generation B.
	 */
	service.present = 0;
	service.publish_unexpected_after_validations = 2;
	service.unexpected_identity = service.identity;
	service.unexpected_identity.pid += 1000;
	service.unexpected_identity.start_time += 10000;

	errno = 0;
	assert(service_lifecycle_probe_targets(&target, 1, &fake_ops, &context,
					       &any_running) ==
	       SERVICE_LIFECYCLE_CHANGED);
	assert(errno == EAGAIN);
	assert(any_running == 0);
	assert(context.validations == 2);
	assert(service.present == 0);
	assert(service.add_unexpected_after_first_scan == 1);
	process_snapshot_release(&target.initial);
}

static void
test_pidfile_notification_preflights_all_targets(void)
{
	struct fake_service service;
	struct fake_context context;
	struct service_lifecycle_target targets[2];

	memset(&service, 0, sizeof(service));
	service.name = "udhcpc";
	service.present = 1;
	service.pidfile_path = "/var/run/udhcpc0.pid";
	service.pidfile_present = 0;
	fake_setup(&context, &service, 1);
	memset(targets, 0, sizeof(targets));
	targets[0].name = "udhcpc";
	targets[0].pidfile = "/var/run/udhcpc0.pid";
	targets[1].name = "udhcpc";
	targets[1].pidfile = "/var/run/udhcpc_viptv.pid";

	/* The first missing PID file leaves ENOENT; the next UNKNOWN read must not inherit it. */
	errno = 0;
	assert(service_lifecycle_notify_targets(targets, 2, &fake_ops, &context,
						SIGUSR2) == SERVICE_LIFECYCLE_UNKNOWN);
	assert(targets[0].initial.state == PROCESS_PRESENCE_ABSENT);
	assert(targets[0].initial.count == 0);
	assert(targets[1].initial.state == PROCESS_PRESENCE_UNKNOWN);
	assert(targets[1].initial.error == EIO);
	assert(context.notification_signals == 0);
	assert(context.term_signals == 0 && context.kill_signals == 0);
	process_snapshot_release(&targets[0].initial);
	process_snapshot_release(&targets[1].initial);
}

static void
test_unknown_notification_inventory_sends_zero_signals(void)
{
	struct fake_service services[2];
	struct fake_context context;
	char *names[] = { "httpd", "miniupnpd", NULL };

	memset(services, 0, sizeof(services));
	services[0].name = "httpd";
	services[1].name = "miniupnpd";
	services[0].present = 1;
	services[1].present = 1;
	services[1].initial_unknown = 1;
	fake_setup(&context, services, 2);

	assert(service_lifecycle_notify(names, SIGUSR1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_UNKNOWN);
	assert(context.notification_signals == 0);
	assert(context.term_signals == 0 && context.kill_signals == 0);
}


static void
test_esrch_notification_rejects_replacement_generation(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "ntpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "ntpd";
	service.present = 1;
	service.notification_signal_error = ESRCH;
	service.change_identity_after_notification = 1;
	fake_setup(&context, &service, 1);

	errno = 0;
	assert(service_lifecycle_notify(names, SIGHUP, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_CHANGED);
	assert(errno == EAGAIN);
	assert(context.notification_signals == 1);
	assert(context.last_notification_signal == SIGHUP);
	assert(service.present == 1);
}

static void
test_changed_notification_preserves_eagain_after_snapshot_release(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "httpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "httpd";
	service.present = 1;
	service.add_unexpected_after_first_scan = 1;
	fake_setup(&context, &service, 1);
	service.unexpected_identity = service.identity;
	service.unexpected_identity.pid = 200;
	service.unexpected_identity.start_time = 2000;
	context.release_errno = EBUSY;

	errno = EINTR;
	assert(service_lifecycle_notify(names, SIGUSR1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_CHANGED);
	assert(errno == EAGAIN);
	assert(context.notification_signals == 0);
	assert(context.term_signals == 0 && context.kill_signals == 0);
}

static void
test_unknown_notification_preserves_inventory_errno(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "httpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "httpd";
	service.present = 1;
	service.initial_unknown = 1;
	service.scan_error = EACCES;
	fake_setup(&context, &service, 1);

	errno = 0;
	assert(service_lifecycle_notify(names, SIGUSR1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_UNKNOWN);
	assert(errno == EACCES);
	assert(context.notification_signals == 0);
	assert(context.term_signals == 0 && context.kill_signals == 0);
}

static void
test_unknown_notification_preserves_validation_errno(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "httpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "httpd";
	service.present = 1;
	service.validate_unknown_initial = 1;
	service.validate_error = EACCES;
	fake_setup(&context, &service, 1);
	context.release_errno = EBUSY;

	errno = EBADF;
	assert(service_lifecycle_notify(names, SIGHUP, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_UNKNOWN);
	assert(errno == EACCES);
	assert(context.validations == 1);
	assert(context.notification_signals == 0);
	assert(context.term_signals == 0 && context.kill_signals == 0);
}

static void
test_unknown_wait_probe_preserves_validation_errno_after_snapshot_release(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "httpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "httpd";
	service.present = 1;
	service.stop_on_term = 1;
	service.validate_unknown_after_term = 1;
	service.validate_error = EACCES;
	fake_setup(&context, &service, 1);
	context.release_errno = EBUSY;

	errno = 0;
	assert(service_lifecycle_stop(names, 2, 1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_UNKNOWN);
	assert(errno == EACCES);
	assert(context.term_signals == 1 && context.kill_signals == 0);
	assert(context.total_sleeps == 0);
}


static void
test_probe_absence_confirmation_preserves_eagain_after_snapshot_release(void)
{
	struct fake_service service;
	struct fake_context context;
	struct service_lifecycle_target target;

	memset(&service, 0, sizeof(service));
	service.name = "pppd";
	service.present = 1;
	service.pidfile_path = "/var/run/ppp10.pid";
	service.pidfile_present = 1;
	service.pidfile_remove_on_term = 1;
	service.stop_on_term = 1;
	service.pidfile_reappear_after_reads = 10;
	fake_setup(&context, &service, 1);
	service.pidfile_replacement_identity = service.identity;
	service.pidfile_replacement_identity.pid = 200;
	service.pidfile_replacement_identity.start_time = 2000;
	memset(&target, 0, sizeof(target));
	target.name = service.name;
	target.pidfile = service.pidfile_path;
	context.release_errno = EBUSY;

	errno = 0;
	assert(service_lifecycle_stop_targets(&target, 1, &fake_ops, &context,
					      2, 0) == SERVICE_LIFECYCLE_CHANGED);
	assert(errno == EAGAIN);
	assert(context.term_signals == 1 && context.kill_signals == 0);
	assert(service.present == 1 && service.pidfile_present == 1);
	process_snapshot_release(&target.initial);
}


static void
test_unknown_identity_preflight_sends_zero_notification_signals(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "httpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "httpd";
	service.present = 1;
	service.validate_unknown_initial = 1;
	fake_setup(&context, &service, 1);

	assert(service_lifecycle_notify(names, SIGHUP, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_UNKNOWN);
	assert(context.notification_signals == 0);
	assert(context.term_signals == 0 && context.kill_signals == 0);
}

static void
test_notification_api_rejects_stop_and_unsupported_signals(void)
{
	struct fake_service service;
	struct fake_context context;
	char *names[] = { "httpd", NULL };

	memset(&service, 0, sizeof(service));
	service.name = "httpd";
	service.present = 1;
	fake_setup(&context, &service, 1);

	assert(service_lifecycle_notify(names, 0, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_FAILED);
	assert(service_lifecycle_notify(names, SIGTERM, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_FAILED);
	assert(service_lifecycle_notify(names, SIGKILL, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_FAILED);
	assert(service_lifecycle_notify(names, SIGSTOP, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_FAILED);
	assert(context.notification_signals == 0);
	assert(context.term_signals == 0 && context.kill_signals == 0);
}

static void
test_entrypoint_errno_contracts(void)
{
	struct fake_context context;
	struct service_lifecycle_target target;
	char *empty[] = { NULL };
	size_t overflow_count = (size_t)-1 / sizeof(target) + 1;

	memset(&context, 0, sizeof(context));
	memset(&target, 0, sizeof(target));

	errno = 0;
	assert(service_lifecycle_notify(NULL, SIGUSR1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_FAILED);
	assert(errno == EINVAL);
	errno = 0;
	assert(service_lifecycle_stop(NULL, 1, 0, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_FAILED);
	assert(errno == EINVAL);

	errno = EINTR;
	assert(service_lifecycle_notify(empty, SIGUSR1, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_STOPPED);
	assert(errno == 0);
	errno = EINTR;
	assert(service_lifecycle_stop(empty, 1, 0, &fake_ops, &context) ==
	       SERVICE_LIFECYCLE_STOPPED);
	assert(errno == 0);

	errno = 0;
	assert(service_lifecycle_notify_targets(NULL, 1, &fake_ops, &context,
						SIGUSR1) ==
	       SERVICE_LIFECYCLE_FAILED);
	assert(errno == EINVAL);
	errno = 0;
	assert(service_lifecycle_stop_targets(NULL, 1, &fake_ops, &context,
					      1, 0) ==
	       SERVICE_LIFECYCLE_FAILED);
	assert(errno == EINVAL);

	errno = 0;
	assert(service_lifecycle_notify_targets(&target, overflow_count,
						&fake_ops, &context, SIGUSR1) ==
	       SERVICE_LIFECYCLE_FAILED);
	assert(errno == EOVERFLOW);
	errno = 0;
	assert(service_lifecycle_stop_targets(&target, overflow_count,
					      &fake_ops, &context, 1, 0) ==
	       SERVICE_LIFECYCLE_FAILED);
	assert(errno == EOVERFLOW);
}


static void
test_result_errno_mapping(void)
{
	assert(service_lifecycle_result_errno(SERVICE_LIFECYCLE_STOPPED, EIO) == 0);
	assert(service_lifecycle_result_errno(SERVICE_LIFECYCLE_FAILED, 0) == EINVAL);
	assert(service_lifecycle_result_errno(SERVICE_LIFECYCLE_FAILED, EACCES) == EACCES);
	assert(service_lifecycle_result_errno(SERVICE_LIFECYCLE_UNKNOWN, 0) == EIO);
	assert(service_lifecycle_result_errno(SERVICE_LIFECYCLE_UNKNOWN, ENOMEM) == ENOMEM);
	assert(service_lifecycle_result_errno(SERVICE_LIFECYCLE_CHANGED, 0) == EAGAIN);
	assert(service_lifecycle_result_errno(SERVICE_LIFECYCLE_CHANGED, EBUSY) == EBUSY);
	assert(service_lifecycle_result_errno(SERVICE_LIFECYCLE_TIMEOUT, 0) == ETIMEDOUT);
	assert(service_lifecycle_result_errno(SERVICE_LIFECYCLE_TIMEOUT, EINTR) == EINTR);
}

static void
test_pidfile_replacement_after_old_exit_blocks_stop_success(void)
{
	struct fake_service service;
	struct fake_context context;
	struct service_lifecycle_target target;

	memset(&service, 0, sizeof(service));
	service.name = "pppd";
	service.present = 1;
	service.pidfile_path = "/var/run/ppp10.pid";
	service.pidfile_present = 1;
	service.stop_on_term = 1;
	service.pidfile_remove_on_term = 1;
	fake_setup(&context, &service, 1);
	service.pidfile_reappear_after_reads = 8;
	service.pidfile_replacement_identity = service.identity;
	service.pidfile_replacement_identity.pid += 1000;
	service.pidfile_replacement_identity.start_time += 10000;
	memset(&target, 0, sizeof(target));
	target.name = service.name;
	target.pidfile = service.pidfile_path;

	errno = 0;
	assert(service_lifecycle_stop_targets(&target, 1, &fake_ops, &context,
					      2, 1) == SERVICE_LIFECYCLE_UNKNOWN);
	assert(errno == EAGAIN);
	assert(service.present == 1 && service.pidfile_present == 1);
	assert(service.pidfile_reads == 8);
	assert(context.term_signals == 1);
	assert(context.kill_signals == 0);
	assert(context.total_sleeps == 0);
	process_snapshot_release(&target.initial);
}


static void
test_pidfile_replacement_after_identity_absence_recheck_blocks_stop_success(void)
{
	struct fake_service service;
	struct fake_context context;
	struct service_lifecycle_target target;

	memset(&service, 0, sizeof(service));
	service.name = "pppd";
	service.present = 1;
	service.pidfile_path = "/var/run/ppp10.pid";
	service.pidfile_present = 1;
	service.stop_on_term = 1;
	service.pidfile_remove_on_term = 1;
	fake_setup(&context, &service, 1);
	service.pidfile_reappear_after_reads = 9;
	service.pidfile_replacement_identity = service.identity;
	service.pidfile_replacement_identity.pid += 1000;
	service.pidfile_replacement_identity.start_time += 10000;
	memset(&target, 0, sizeof(target));
	target.name = service.name;
	target.pidfile = service.pidfile_path;

	errno = 0;
	assert(service_lifecycle_stop_targets(&target, 1, &fake_ops, &context,
					      2, 1) == SERVICE_LIFECYCLE_UNKNOWN);
	assert(errno == EAGAIN);
	assert(service.present == 1 && service.pidfile_present == 1);
	assert(service.pidfile_reads == 9);
	assert(context.term_signals == 1);
	assert(context.kill_signals == 0);
	assert(context.total_sleeps == 0);
	process_snapshot_release(&target.initial);
}


static void
test_removed_pidfile_while_process_runs_blocks_stop_success(void)
{
	struct fake_service service;
	struct fake_context context;
	struct service_lifecycle_target target;

	memset(&service, 0, sizeof(service));
	service.name = "pppd";
	service.present = 1;
	service.pidfile_path = "/var/run/ppp10.pid";
	service.pidfile_present = 1;
	service.pidfile_remove_on_term = 1;
	fake_setup(&context, &service, 1);
	memset(&target, 0, sizeof(target));
	target.name = service.name;
	target.pidfile = service.pidfile_path;

	errno = 0;
	assert(service_lifecycle_stop_targets(&target, 1, &fake_ops, &context,
					      2, 1) == SERVICE_LIFECYCLE_UNKNOWN);
	assert(errno == EAGAIN);
	assert(service.present == 1 && service.pidfile_present == 0);
	assert(context.term_signals == 1);
	assert(context.kill_signals == 0);
	assert(context.total_sleeps == 0);
	process_snapshot_release(&target.initial);
}


static void
test_absent_pidfile_does_not_block_service_stop(void)
{
	struct fake_service services[2];
	struct fake_context context;
	struct service_lifecycle_target targets[2];

	memset(services, 0, sizeof(services));
	services[0].name = "pptpd";
	services[0].present = 1;
	services[0].stop_on_term = 1;
	services[1].name = "pppd";
	services[1].pidfile_path = "/var/run/ppp10.pid";
	fake_setup(&context, services, 2);
	memset(targets, 0, sizeof(targets));
	targets[0].name = "pptpd";
	targets[1].name = "pppd";
	targets[1].pidfile = services[1].pidfile_path;
	targets[1].force_only = 1;
	assert(service_lifecycle_stop_targets(targets, 2, &fake_ops, &context,
					      1, 1) == SERVICE_LIFECYCLE_STOPPED);
	assert(context.term_signals == 1);
	assert(context.kill_signals == 0);
	process_snapshot_release(&targets[0].initial);
	process_snapshot_release(&targets[1].initial);
}

static void
test_pidfile_only_targets_do_not_require_process_scan(void)
{
	struct fake_service service;
	struct fake_context context;
	struct service_lifecycle_target target;
	struct service_lifecycle_ops pidfile_only_ops;

	memset(&service, 0, sizeof(service));
	service.name = "pidfile-only";
	service.present = 1;
	service.stop_on_term = 1;
	service.pidfile_path = "/var/run/pidfile-only.pid";
	service.pidfile_present = 1;
	service.pidfile_remove_on_term = 1;
	fake_setup(&context, &service, 1);
	pidfile_only_ops = fake_ops;
	pidfile_only_ops.scan = NULL;
	memset(&target, 0, sizeof(target));
	target.name = service.name;
	target.pidfile = service.pidfile_path;

	assert(service_lifecycle_stop_targets(&target, 1, &pidfile_only_ops,
					      &context, 1, 0) ==
	       SERVICE_LIFECYCLE_STOPPED);
	assert(context.scans == 0);
	assert(context.term_signals == 1);
	assert(context.kill_signals == 0);
	process_snapshot_release(&target.initial);

	memset(&service, 0, sizeof(service));
	service.name = "pidfile-only";
	service.present = 1;
	service.pidfile_path = "/var/run/pidfile-only.pid";
	service.pidfile_present = 1;
	fake_setup(&context, &service, 1);
	memset(&target, 0, sizeof(target));
	target.name = service.name;
	target.pidfile = service.pidfile_path;

	assert(service_lifecycle_notify_targets(&target, 1, &pidfile_only_ops,
						&context, SIGUSR1) ==
	       SERVICE_LIFECYCLE_STOPPED);
	assert(context.scans == 0);
	assert(context.notification_signals == 1);
	assert(context.term_signals == 0 && context.kill_signals == 0);
	process_snapshot_release(&target.initial);
}

static void
test_overlapping_name_and_pidfile_targets_signal_once(void)
{
	struct fake_service service;
	struct fake_context context;
	struct service_lifecycle_target targets[2];

	memset(&service, 0, sizeof(service));
	service.name = "detect_internet";
	service.present = 1;
	service.stop_on_term = 2;
	service.pidfile_path = "/var/run/detect_internet.pid";
	service.pidfile_present = 1;
	fake_setup(&context, &service, 1);
	memset(targets, 0, sizeof(targets));
	targets[0].name = service.name;
	targets[1].name = service.name;
	targets[1].pidfile = service.pidfile_path;

	assert(service_lifecycle_stop_targets(targets, 2, &fake_ops, &context,
					      2, 0) == SERVICE_LIFECYCLE_STOPPED);
	/* The process remains alive during the grace period, exposing duplicate TERM. */
	assert(context.term_signals == 1);
	assert(context.kill_signals == 0);
	assert(context.total_sleeps == 2);
	process_snapshot_release(&targets[0].initial);
	process_snapshot_release(&targets[1].initial);
}


static void
test_overlapping_name_and_pidfile_notifications_signal_once(void)
{
	struct fake_service service;
	struct fake_context context;
	struct service_lifecycle_target targets[2];

	memset(&service, 0, sizeof(service));
	service.name = "detect_link";
	service.present = 1;
	service.pidfile_path = "/var/run/detect_link.pid";
	service.pidfile_present = 1;
	fake_setup(&context, &service, 1);
	memset(targets, 0, sizeof(targets));
	targets[0].name = service.name;
	targets[1].name = service.name;
	targets[1].pidfile = service.pidfile_path;

	assert(service_lifecycle_notify_targets(targets, 2, &fake_ops, &context,
						SIGUSR1) == SERVICE_LIFECYCLE_STOPPED);
	assert(context.notification_signals == 1);
	assert(context.term_signals == 0 && context.kill_signals == 0);
	process_snapshot_release(&targets[0].initial);
	process_snapshot_release(&targets[1].initial);
}


static void
test_overlapping_name_and_pidfile_kill_targets_signal_once(void)
{
	struct fake_service service;
	struct fake_context context;
	struct service_lifecycle_target targets[2];

	memset(&service, 0, sizeof(service));
	service.name = "pppd";
	service.present = 1;
	service.pidfile_path = "/var/run/ppp10.pid";
	service.pidfile_present = 1;
	fake_setup(&context, &service, 1);
	memset(targets, 0, sizeof(targets));
	targets[0].name = service.name;
	targets[1].name = service.name;
	targets[1].pidfile = service.pidfile_path;

	/*
	 * Keep the fake daemon alive across both signals: duplicate target
	 * selectors must not receive repeated TERM or KILL in one stop pass.
	 */
	assert(service_lifecycle_stop_targets(targets, 2, &fake_ops, &context,
					      1, 1) == SERVICE_LIFECYCLE_TIMEOUT);
	assert(context.term_signals == 1);
	assert(context.kill_signals == 1);
	process_snapshot_release(&targets[0].initial);
	process_snapshot_release(&targets[1].initial);
}


int
main(void)
{
	test_pidfile_wait_ignores_unselected_pppd_processes();
	test_unknown_first_middle_last_sends_zero_signals();
	test_full_preflight_finishes_before_first_term();
	test_unknown_during_term_wait_blocks_kill_and_followup();
	test_wait_rejects_inconsistent_process_snapshots();
	test_unknown_before_kill_blocks_kill();
	test_pid_start_time_change_blocks_escalation();
	test_new_pid_during_preflight_is_eagain();
	test_disappearance_before_signal_is_not_signalled();
	test_process_replacement_after_preflight_validation_blocks_notification();
	test_process_replacement_after_probe_absence_validation_blocks_stop_success();
	test_esrch_after_signal_race_is_confirmed_absent();
	test_esrch_without_confirmed_exit_remains_failure();
	test_esrch_after_signal_race_accepts_replacement_generation();
	test_esrch_recheck_unknown_preserves_identity_error();
	test_esrch_pidfile_target_confirms_process_exit();
	test_esrch_pidfile_recheck_rejects_replacement_generation();
	test_identity_unknown_in_preflight_sends_zero();
	test_force_kill_revalidates_and_waits_for_exit();
	test_nonforced_timeout_blocks_followup();
	test_sleep_failure_blocks_force_kill();
	test_delayed_exit_and_empty_list();
	test_pidfile_scan_errno_is_consistent();
	test_pidfile_unknown_blocks_entire_preflight();
	test_pidfile_identity_change_blocks_escalation();
	test_pidfile_replacement_before_signal_blocks_original_target();
	test_pidfile_replacement_during_validation_blocks_original_signal();
	test_pidfile_post_validation_read_error_blocks_signal();
	test_pidfile_replacement_during_validation_blocks_notification();
	test_pidfile_argv2_change_during_validation_blocks_notification();
	test_force_only_pidfile_target_skips_term_and_joins_kill();
	test_identity_bound_notification_preflights_all_targets();
	test_pidfile_notification_preflights_all_targets();
	test_unknown_notification_inventory_sends_zero_signals();
	test_esrch_notification_rejects_replacement_generation();
	test_changed_notification_preserves_eagain_after_snapshot_release();
	test_unknown_notification_preserves_inventory_errno();
	test_unknown_notification_preserves_validation_errno();
	test_unknown_wait_probe_preserves_validation_errno_after_snapshot_release();
	test_probe_absence_confirmation_preserves_eagain_after_snapshot_release();
	test_unknown_identity_preflight_sends_zero_notification_signals();
	test_notification_api_rejects_stop_and_unsupported_signals();
	test_pidfile_replacement_after_old_exit_blocks_stop_success();
	test_pidfile_replacement_after_identity_absence_recheck_blocks_stop_success();
	test_removed_pidfile_while_process_runs_blocks_stop_success();
	test_absent_pidfile_does_not_block_service_stop();
	test_pidfile_only_targets_do_not_require_process_scan();
	test_overlapping_name_and_pidfile_targets_signal_once();
	test_overlapping_name_and_pidfile_notifications_signal_once();
	test_overlapping_name_and_pidfile_kill_targets_signal_once();
	test_entrypoint_errno_contracts();
	test_result_errno_mapping();
	return 0;
}
