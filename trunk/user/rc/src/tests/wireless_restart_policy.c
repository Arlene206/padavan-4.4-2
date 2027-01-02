#include "wireless_restart_policy.h"
#include "wireless_radio_policy.h"
#include "wireless_auth_start_rollback_policy.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static int generator_calls;
static int generator_argument;
static int generator_status;
static int marker_calls;
static int marker_status;
static char marker_name[32];
static int marker_value;

static int
fake_write_marker(const char *name, int value)
{
    marker_calls++;
    snprintf(marker_name, sizeof(marker_name), "%s", name ? name : "");
    marker_value = value;
    return marker_status;
}

static int
fake_generate_config(int disable_autoscan)
{
    generator_calls++;
    generator_argument = disable_autoscan;
    return generator_status;
}

static int
test_no_reload_skips_generator(void)
{
    generator_calls = 0;
    if (wireless_restart_preflight(0, fake_generate_config) != 0)
        return 1;
    if (generator_calls != 0)
        return 1;
    if (wireless_restart_preflight(0, NULL) != 0)
        return 1;
    return 0;
}

static int
test_reload_generates_once_before_caller_continues(void)
{
    generator_calls = 0;
    generator_argument = -1;
    generator_status = 0;

    if (wireless_restart_preflight(1, fake_generate_config) != 0)
        return 1;
    if (generator_calls != 1 || generator_argument != 0)
        return 1;
    return 0;
}

static int
test_generation_failure_is_propagated(void)
{
    generator_calls = 0;
    generator_status = -EACCES;

    if (wireless_restart_preflight(1, fake_generate_config) != -EACCES)
        return 1;
    if (generator_calls != 1)
        return 1;
    return 0;
}

static int
test_missing_generator_fails_closed(void)
{
    if (wireless_restart_preflight(1, NULL) != -EINVAL)
        return 1;
    return 0;
}

static int
test_nonnegative_generator_status_is_preserved(void)
{
    generator_calls = 0;
    generator_status = 1;

    if (wireless_restart_preflight(1, fake_generate_config) != 1)
        return 1;
    if (generator_calls != 1)
        return 1;
    return 0;
}

static int
test_reload_marker_is_written_only_when_requested(void)
{
    marker_calls = 0;
    marker_status = 0;
    marker_name[0] = '\0';
    marker_value = 0;

    if (wireless_restart_publish_marker(0, NULL, NULL) != 0 ||
        marker_calls != 0)
        return 1;
    if (wireless_restart_publish_marker(
            1, "reload_svc_wl", fake_write_marker) != 0)
        return 1;
    return marker_calls != 1 ||
           strcmp(marker_name, "reload_svc_wl") != 0 ||
           marker_value != 1;
}

static int
test_reload_marker_write_failure_is_propagated(void)
{
    marker_calls = 0;
    marker_status = -EIO;
    if (wireless_restart_publish_marker(
            1, "reload_svc_rt", fake_write_marker) != -EIO)
        return 1;
    return marker_calls != 1 ||
           strcmp(marker_name, "reload_svc_rt") != 0 ||
           marker_value != 1;
}

static int
test_marker_failure_is_reported_without_suppressing_radio_recovery(void)
{
    int status;
    int restart_status = 0;
    int restart_errno;

    marker_calls = 0;
    marker_status = -1;
    errno = ENOSPC;
    status = wireless_restart_publish_marker(
        1, "reload_svc_wl", fake_write_marker);
    if (status != -1 || marker_calls != 1)
        return 1;

    restart_errno = wireless_restart_failure_errno(status, errno);
    if (restart_status == 0)
        restart_status = wireless_restart_failure_status(status, restart_errno);
    if (restart_status != -ENOSPC || restart_errno != ENOSPC)
        return 1;

    /* A later successful startup or failed rollback must not replace it. */
    restart_status = wireless_restart_rollback_status(restart_status, 0);
    restart_status = wireless_restart_rollback_status(restart_status, -EIO);
    return restart_status != -ENOSPC;
}

static int
test_marker_failure_remains_primary_on_later_start_failure(void)
{
    int restart_status = wireless_radio_restart_status(0, -EIO);

    if (restart_status != -EIO)
        return 1;

    /* The later startup/rollback error must not replace the earlier marker error. */
    if (wireless_restart_rollback_status(restart_status, -1) != -EIO)
        return 1;

    /* Preserve the existing startup failure when marker publication succeeded. */
    return wireless_restart_rollback_status(0, -1) != -1;
}

static int
test_reload_marker_rejects_missing_writer_or_name(void)
{
    marker_calls = 0;
    if (wireless_restart_publish_marker(1, "reload_svc_wl", NULL) != -EINVAL ||
        wireless_restart_publish_marker(1, NULL, fake_write_marker) != -EINVAL ||
        wireless_restart_publish_marker(1, "", fake_write_marker) != -EINVAL)
        return 1;
    return marker_calls != 0;
}

static int
test_apcli_wan_action_stops_unavailable_selected_radio(void)
{
    if (wireless_restart_apcli_wan_transition_action(
            1, 0, 1, 0, 0, 1, 1) != WIRELESS_RESTART_APCLI_WAN_STOP)
        return 1;
    if (wireless_restart_apcli_wan_transition_action(
            0, 0, 0, 0, 0, 1, 1) != WIRELESS_RESTART_APCLI_WAN_STOP)
        return 1;
    /* The selected WISP may be the peer band during a DBDC restart. */
    if (wireless_restart_apcli_wan_transition_action(
            0, 1, 1, 1, 0, 1, 1) != WIRELESS_RESTART_APCLI_WAN_STOP)
        return 1;
    if (wireless_restart_apcli_wan_transition_action(
            1, 1, 0, 1, 0, 1, 1) != WIRELESS_RESTART_APCLI_WAN_STOP)
        return 1;
    /* An enabled radio whose startup failed must also stop WAN. */
    if (wireless_restart_apcli_wan_transition_action(
            1, 1, 1, 0, 0, 0, 1) != WIRELESS_RESTART_APCLI_WAN_STOP)
        return 1;
    if (wireless_restart_apcli_wan_transition_action(
            2, 0, 1, 0, 0, 1, 1) != WIRELESS_RESTART_APCLI_WAN_KEEP)
        return 1;
    /*
     * If the primary DBDC startup fails but the peer band was restored,
     * a WISP bound to that peer remains eligible for WAN reconnect.
     */
    if (wireless_restart_apcli_wan_transition_action(
            1, 1, 0, 1, 1, 0, 1) != WIRELESS_RESTART_APCLI_WAN_RECONNECT)
        return 1;
    if (wireless_restart_apcli_wan_transition_action(
            0, 1, 1, 1, 1, 0, 1) != WIRELESS_RESTART_APCLI_WAN_RECONNECT)
        return 1;
    if (wireless_restart_apcli_wan_transition_action(
            1, 1, 0, 1, 1, 0, 0) != WIRELESS_RESTART_APCLI_WAN_STOP)
        return 1;
    return 0;
}


enum { APCLI_SNAPSHOT_BEGIN=1, APCLI_SNAPSHOT_MODE=2,
       APCLI_SNAPSHOT_WISP=3, APCLI_SNAPSHOT_MAN=4, APCLI_SNAPSHOT_END=5 };

typedef struct apcli_snapshot_test_context {
    int active, calls[5], call_count;
    int begin_status, begin_errno, mode_status, mode_errno, is_ap_mode;
    int wisp_status, wisp_errno;
    const char *wisp_ifname;
    int man_status, man_errno;
    const char *man_ifname;
    int end_status, end_errno;
} apcli_snapshot_test_context_t;

static int apcli_snapshot_test_begin(void *opaque)
{
    apcli_snapshot_test_context_t *c=(apcli_snapshot_test_context_t *)opaque;
    if(!c||c->call_count>=5)return EINVAL;
    c->calls[c->call_count++]=APCLI_SNAPSHOT_BEGIN;
    if(c->begin_status){errno=c->begin_errno;return c->begin_status;}
    c->active=1;return 0;
}
static int apcli_snapshot_test_mode(void *opaque,int *mode)
{
    apcli_snapshot_test_context_t *c=(apcli_snapshot_test_context_t *)opaque;
    if(!c||!c->active||!mode||c->call_count>=5)return EINVAL;
    c->calls[c->call_count++]=APCLI_SNAPSHOT_MODE;
    if(c->mode_status){errno=c->mode_errno;return c->mode_status;}
    *mode=c->is_ap_mode;return 0;
}
static int apcli_snapshot_test_wisp(void *opaque,const char **ifname)
{
    apcli_snapshot_test_context_t *c=(apcli_snapshot_test_context_t *)opaque;
    if(!c||!c->active||!ifname||c->call_count>=5)return EINVAL;
    c->calls[c->call_count++]=APCLI_SNAPSHOT_WISP;
    if(c->wisp_status){errno=c->wisp_errno;return c->wisp_status;}
    *ifname=c->wisp_ifname;return 0;
}
static int apcli_snapshot_test_man(void *opaque,char *ifname,size_t size)
{
    apcli_snapshot_test_context_t *c=(apcli_snapshot_test_context_t *)opaque;
    size_t length;
    if(!c||!c->active||!ifname||!size||c->call_count>=5)return EINVAL;
    c->calls[c->call_count++]=APCLI_SNAPSHOT_MAN;
    if(c->man_status){errno=c->man_errno;return c->man_status;}
    length=strlen(c->man_ifname?c->man_ifname:"");
    if(length>=size){errno=ENAMETOOLONG;return -1;}
    memcpy(ifname,c->man_ifname?c->man_ifname:"",length+1);return 0;
}
static int apcli_snapshot_test_end(void *opaque)
{
    apcli_snapshot_test_context_t *c=(apcli_snapshot_test_context_t *)opaque;
    if(!c||!c->active||c->call_count>=5)return EINVAL;
    c->calls[c->call_count++]=APCLI_SNAPSHOT_END;c->active=0;
    if(c->end_status){errno=c->end_errno;return c->end_status;}
    return 0;
}
static const wireless_restart_apcli_snapshot_ops_t apcli_snapshot_test_ops={
    apcli_snapshot_test_begin,apcli_snapshot_test_mode,apcli_snapshot_test_wisp,
    apcli_snapshot_test_man,apcli_snapshot_test_end
};
static int apcli_snapshot_test_read(apcli_snapshot_test_context_t *c,int *mode,
                                    char *man,size_t size,const char **wisp)
{
    return wireless_restart_apcli_wan_snapshot_read(
        &apcli_snapshot_test_ops,c,1,mode,man,size,wisp);
}

static int test_apcli_snapshot_reads_mode_wisp_and_man_in_one_transaction(void)
{
    apcli_snapshot_test_context_t c;
    int mode=9;
    char man[16]="stale";
    const char *wisp="stale";
    memset(&c,0,sizeof(c));c.wisp_ifname="apcli0";c.man_ifname="apcli0";
    if(apcli_snapshot_test_read(&c,&mode,man,sizeof(man),&wisp)!=0)return 1;
    if(c.call_count!=5||c.active)return 1;
    if(c.calls[0]!=APCLI_SNAPSHOT_BEGIN||c.calls[1]!=APCLI_SNAPSHOT_MODE||
       c.calls[2]!=APCLI_SNAPSHOT_WISP||c.calls[3]!=APCLI_SNAPSHOT_MAN||
       c.calls[4]!=APCLI_SNAPSHOT_END)return 1;
    return mode!=0||strcmp(man,"apcli0")!=0||wisp!=c.wisp_ifname;
}
static int test_apcli_snapshot_skips_router_only_reads_in_ap_mode(void)
{
    apcli_snapshot_test_context_t c;
    int mode=0;char man[16]="stale";const char *wisp="stale";
    memset(&c,0,sizeof(c));c.is_ap_mode=1;c.wisp_ifname="apcli0";c.man_ifname="apcli0";
    if(apcli_snapshot_test_read(&c,&mode,man,sizeof(man),&wisp)!=0)return 1;
    if(c.call_count!=3||c.active||c.calls[0]!=APCLI_SNAPSHOT_BEGIN||
       c.calls[1]!=APCLI_SNAPSHOT_MODE||c.calls[2]!=APCLI_SNAPSHOT_END)return 1;
    return mode!=1||man[0]!='\0'||wisp!=NULL;
}
static int test_apcli_snapshot_preserves_read_error_when_release_also_fails(void)
{
    apcli_snapshot_test_context_t c;
    int mode=9,status;char man[16]="stale";const char *wisp="stale";
    memset(&c,0,sizeof(c));c.wisp_status=-1;c.wisp_errno=EACCES;
    c.end_status=-1;c.end_errno=EPERM;c.wisp_ifname="apcli0";c.man_ifname="apcli0";
    status=apcli_snapshot_test_read(&c,&mode,man,sizeof(man),&wisp);
    if(status!=EACCES||errno!=EACCES||c.call_count!=4||c.active||
       c.calls[3]!=APCLI_SNAPSHOT_END)return 1;
    return mode!=0||man[0]!='\0'||wisp!=NULL;
}
static int test_apcli_snapshot_invalidates_values_on_close_failure(void)
{
    apcli_snapshot_test_context_t c;
    int mode=9,status;char man[16]="stale";const char *wisp="stale";
    memset(&c,0,sizeof(c));c.end_status=-1;c.end_errno=EIO;
    c.wisp_ifname="apcli0";c.man_ifname="apcli0";
    status=apcli_snapshot_test_read(&c,&mode,man,sizeof(man),&wisp);
    if(status!=EIO||errno!=EIO||c.call_count!=5||c.active)return 1;
    return mode!=0||man[0]!='\0'||wisp!=NULL;
}
static int test_apcli_snapshot_begin_failure_does_not_read_or_release(void)
{
    apcli_snapshot_test_context_t c;
    int mode=9,status;char man[16]="stale";const char *wisp="stale";
    memset(&c,0,sizeof(c));c.begin_status=-1;c.begin_errno=EBUSY;
    status=apcli_snapshot_test_read(&c,&mode,man,sizeof(man),&wisp);
    if(status!=EBUSY||errno!=EBUSY||c.call_count!=1||c.active)return 1;
    return mode!=0||man[0]!='\0'||wisp!=NULL;
}
static int test_apcli_snapshot_rejects_invalid_mode_before_wisp_reads(void)
{
    apcli_snapshot_test_context_t c;
    int mode=9,status;char man[16]="stale";const char *wisp="stale";
    memset(&c,0,sizeof(c));c.is_ap_mode=2;c.wisp_ifname="apcli0";c.man_ifname="apcli0";
    status=apcli_snapshot_test_read(&c,&mode,man,sizeof(man),&wisp);
    if(status!=EINVAL||errno!=EINVAL||c.call_count!=3||c.active||
       c.calls[0]!=APCLI_SNAPSHOT_BEGIN||c.calls[1]!=APCLI_SNAPSHOT_MODE||
       c.calls[2]!=APCLI_SNAPSHOT_END)return 1;
    return mode!=0||man[0]!='\0'||wisp!=NULL;
}

static int
test_apcli_wan_reconnect_tracks_both_restarted_dbdc_bands(void)
{
    if (!wireless_restart_apcli_wan_reconnect_required(1, 1, 1, 0, 0))
        return 1;

    /* Mirror the primary-radio and DBDC peer cases for a 2.4GHz restart. */
    if (!wireless_restart_apcli_wan_reconnect_required(0, 1, 0, 0, 0))
        return 1;
    if (wireless_restart_apcli_wan_reconnect_required(0, 1, 1, 0, 0))
        return 1;
    if (!wireless_restart_apcli_wan_reconnect_required(0, 0, 1, 1, 1))
        return 1;
    if (wireless_restart_apcli_wan_reconnect_required(0, 0, 1, 1, 0))
        return 1;
    if (wireless_restart_apcli_wan_reconnect_required(0, 0, 1, 0, 1))
        return 1;
    if (!wireless_restart_apcli_wan_reconnect_required(1, 0, 0, 1, 1))
        return 1;
    if (wireless_restart_apcli_wan_reconnect_required(1, 0, 0, 1, 0))
        return 1;
    if (wireless_restart_apcli_wan_reconnect_required(1, 0, 0, 0, 1))
        return 1;
    if (wireless_restart_apcli_wan_reconnect_required(1, 0, -1, 1, 1))
        return 1;
    if (wireless_restart_apcli_wan_reconnect_required(2, 1, 1, 1, 1))
        return 1;
    return 0;
}

typedef struct wireless_restart_restore_test_context {
    int calls;
    int order[3];
    int statuses[3];
} wireless_restart_restore_test_context_t;

static int
fake_restore_ap(void *opaque)
{
    wireless_restart_restore_test_context_t *context =
        (wireless_restart_restore_test_context_t *)opaque;
    context->order[context->calls] = 1;
    return context->statuses[context->calls++];
}

static int
fake_restore_wds(void *opaque)
{
    wireless_restart_restore_test_context_t *context =
        (wireless_restart_restore_test_context_t *)opaque;
    context->order[context->calls] = 2;
    return context->statuses[context->calls++];
}

static int
fake_restore_apcli(void *opaque)
{
    wireless_restart_restore_test_context_t *context =
        (wireless_restart_restore_test_context_t *)opaque;
    context->order[context->calls] = 3;
    return context->statuses[context->calls++];
}

static int
test_stop_failure_recovery_attempts_every_interface(void)
{
    static const wireless_restart_restore_ops_t operations = {
        fake_restore_ap, fake_restore_wds, fake_restore_apcli
    };
    wireless_restart_restore_test_context_t context;
    int status;

    memset(&context, 0, sizeof(context));
    context.statuses[0] = -EBUSY;
    context.statuses[1] = -EACCES;
    context.statuses[2] = -ENODEV;
    status = wireless_restart_restore_interfaces(&operations, &context);
    if (status != -EBUSY || context.calls != 3 ||
        context.order[0] != 1 || context.order[1] != 2 ||
        context.order[2] != 3)
        return 1;

    /* A successful AP start must not erase the first later restore failure. */
    memset(&context, 0, sizeof(context));
    context.statuses[1] = -EACCES;
    context.statuses[2] = -EIO;
    status = wireless_restart_restore_interfaces(&operations, &context);
    if (status != -EACCES || context.calls != 3 ||
        context.order[0] != 1 || context.order[1] != 2 ||
        context.order[2] != 3)
        return 1;

    return wireless_restart_restore_interfaces(NULL, &context) != -EINVAL;
}

static int
test_stop_failure_rollback_preserves_restore_and_isolation_errors(void)
{
    /* Interface restoration remains the primary failure. */
    if (wireless_restart_rollback_status(-EBUSY, -EACCES) != -EBUSY)
        return 1;

    /* Guest-isolation or later WAN recovery errors remain visible otherwise. */
    if (wireless_restart_rollback_status(0, -EIO) != -EIO ||
        wireless_restart_rollback_status(0, -ENETUNREACH) != -ENETUNREACH)
        return 1;

    /* A later WAN failure must not replace an earlier restore failure. */
    if (wireless_restart_rollback_status(-EIO, -ENETUNREACH) != -EIO)
        return 1;

    /* Auth startup remains primary while a partial-start stop error is kept. */
    if (wireless_restart_rollback_status(-EIO, -ESRCH) != -EIO ||
        wireless_restart_rollback_status(0, -ESRCH) != -ESRCH)
        return 1;

    return wireless_restart_rollback_status(0, 0) != 0;
}


static int
test_authenticator_stop_requires_absent_postcondition(void)
{
    if (wireless_restart_authenticator_stop_status(0, 1, 0, 0) != 0)
        return 1;
    if (wireless_restart_authenticator_stop_status(-ESRCH, 1, 0, 0) != 0)
        return 1;
    if (wireless_restart_authenticator_stop_status(0, 0, 1, 0) != -EBUSY)
        return 1;
    if (wireless_restart_authenticator_stop_status(-EIO, 0, 1, 0) != -EIO)
        return 1;
    if (wireless_restart_authenticator_stop_status(0, 0, 0, EACCES) != -EACCES)
        return 1;
    if (wireless_restart_authenticator_stop_status(EBUSY, 0, 1, 0) != -EIO)
        return 1;
    return wireless_restart_authenticator_stop_status(0, 0, 0, 0) != -EIO;
}

static int
test_authenticator_stop_failure_triggers_guest_fail_closed(void)
{
    int rollback_status;

    rollback_status = wireless_restart_rollback_status(
        0, wireless_restart_authenticator_stop_status(EBUSY, 0, 1, 0));
    if (rollback_status >= 0)
        return 1;
    return wireless_restart_start_failure_requires_guest_fail_closed(
        -EIO, rollback_status) ? 0 : 1;
}

static int
test_rollback_status_preserves_chronological_first_error(void)
{
    int rollback_status;

    rollback_status = -EACCES;
    rollback_status = wireless_restart_rollback_status(
        rollback_status, -ENODEV);
    rollback_status = wireless_restart_rollback_status(
        rollback_status, -EBUSY);
    if (rollback_status != -EACCES)
        return 1;

    rollback_status = wireless_restart_rollback_status(0, -ENODEV);
    rollback_status = wireless_restart_rollback_status(
        rollback_status, -EBUSY);
    return rollback_status != -ENODEV;
}

static int
test_authenticator_stop_failure_never_restores_unconfirmed_band(void)
{
	unsigned int mask;

	/* An unconfirmed primary stop must not authorize either radio. */
	mask = wireless_restart_auth_restore_mask(-EIO, 0, 0);
	if (mask != 0)
		return 1;

	/* A confirmed primary stop permits only that band when peer stop fails. */
	mask = wireless_restart_auth_restore_mask(0, 1, -EIO);
	if (mask != WIRELESS_RESTART_AUTH_RESTORE_PRIMARY)
		return 1;

	/* Both radios become eligible only after both stops are confirmed. */
	mask = wireless_restart_auth_restore_mask(0, 1, 0);
	if (mask != (WIRELESS_RESTART_AUTH_RESTORE_PRIMARY |
		     WIRELESS_RESTART_AUTH_RESTORE_PEER))
		return 1;

	/* An untouched peer is not a confirmed-stop restore target. */
	mask = wireless_restart_auth_restore_mask(0, 0, 0);
	if (mask != WIRELESS_RESTART_AUTH_RESTORE_PRIMARY)
		return 1;

	return wireless_restart_auth_restore_mask(0, 2, 0) != 0;
}

enum wireless_peer_restore_test_event {
	WIRELESS_PEER_RESTORE_BAND = 1,
	WIRELESS_PEER_START_AUTH,
	WIRELESS_PEER_STOP_AUTH,
	WIRELESS_PEER_STOP_INTERFACES,
	WIRELESS_PEER_FAIL_CLOSED
};

typedef struct wireless_peer_restore_test_context {
	int event_count;
	int events[5];
	int restore_status;
	int auth_start_status;
	int auth_stop_status;
	int interface_stop_status;
	int fail_closed_calls;
	int fail_closed_status;
} wireless_peer_restore_test_context_t;

static int
wireless_peer_test_restore(void *opaque)
{
	wireless_peer_restore_test_context_t *context =
		(wireless_peer_restore_test_context_t *)opaque;
	context->events[context->event_count++] = WIRELESS_PEER_RESTORE_BAND;
	return context->restore_status;
}

static int
wireless_peer_test_start_auth(void *opaque)
{
	wireless_peer_restore_test_context_t *context =
		(wireless_peer_restore_test_context_t *)opaque;
	context->events[context->event_count++] = WIRELESS_PEER_START_AUTH;
	return context->auth_start_status;
}

static int
wireless_peer_test_stop_auth(void *opaque)
{
	wireless_peer_restore_test_context_t *context =
		(wireless_peer_restore_test_context_t *)opaque;
	context->events[context->event_count++] = WIRELESS_PEER_STOP_AUTH;
	return context->auth_stop_status;
}

static int
wireless_peer_test_stop_interfaces(void *opaque)
{
	wireless_peer_restore_test_context_t *context =
		(wireless_peer_restore_test_context_t *)opaque;
	context->events[context->event_count++] = WIRELESS_PEER_STOP_INTERFACES;
	return context->interface_stop_status;
}

static void
wireless_peer_test_fail_closed(void *opaque, int status)
{
	wireless_peer_restore_test_context_t *context =
		(wireless_peer_restore_test_context_t *)opaque;
	context->events[context->event_count++] = WIRELESS_PEER_FAIL_CLOSED;
	context->fail_closed_calls++;
	context->fail_closed_status = status;
}

static int
test_dbdc_peer_restore_runs_auth_and_preserves_restore_error(void)
{
	static const wireless_restart_peer_restore_ops_t operations = {
		wireless_peer_test_restore,
		wireless_peer_test_start_auth,
		wireless_peer_test_stop_auth,
		wireless_peer_test_stop_interfaces,
		wireless_peer_test_fail_closed
	};
	wireless_peer_restore_test_context_t context;
	wireless_restart_peer_restore_ops_t incomplete_operations;
	int auth_start_status, auth_cleanup_status, interface_cleanup_status;
	int status;

	/* A partial interface restore must be cleaned up before auth startup. */
	memset(&context, 0, sizeof(context));
	context.restore_status = -EACCES;
	context.auth_start_status = 0;
	context.interface_stop_status = 0;
	status = wireless_restart_peer_restore_run(
		&operations, &context, &auth_start_status,
		&auth_cleanup_status, &interface_cleanup_status);
	if (status != -EACCES || context.event_count != 2 ||
	    context.events[0] != WIRELESS_PEER_RESTORE_BAND ||
	    context.events[1] != WIRELESS_PEER_STOP_INTERFACES ||
	    auth_start_status != 0 || auth_cleanup_status != 0 ||
	    interface_cleanup_status != 0 || context.fail_closed_calls != 0)
		return 1;

	/* A failed rollback remains secondary and triggers fail-closed recovery. */
	memset(&context, 0, sizeof(context));
	context.restore_status = -EACCES;
	context.auth_start_status = 0;
	context.interface_stop_status = -ENODEV;
	status = wireless_restart_peer_restore_run(
		&operations, &context, &auth_start_status,
		&auth_cleanup_status, &interface_cleanup_status);
	if (status != -EACCES || context.event_count != 3 ||
	    context.events[0] != WIRELESS_PEER_RESTORE_BAND ||
	    context.events[1] != WIRELESS_PEER_STOP_INTERFACES ||
	    context.events[2] != WIRELESS_PEER_FAIL_CLOSED ||
	    auth_start_status != 0 || auth_cleanup_status != 0 ||
	    interface_cleanup_status != -ENODEV ||
	    context.fail_closed_calls != 1 ||
	    context.fail_closed_status != -ENODEV)
		return 1;

	/* Stop restored VIFs before stopping a failed authenticator. */
	memset(&context, 0, sizeof(context));
	context.auth_start_status = -EIO;
	context.auth_stop_status = -EBUSY;
	context.interface_stop_status = 0;
	status = wireless_restart_peer_restore_run(
		&operations, &context, &auth_start_status,
		&auth_cleanup_status, &interface_cleanup_status);
	if (status != -EIO || context.event_count != 5 ||
	    context.events[0] != WIRELESS_PEER_RESTORE_BAND ||
	    context.events[1] != WIRELESS_PEER_START_AUTH ||
	    context.events[2] != WIRELESS_PEER_STOP_INTERFACES ||
	    context.events[3] != WIRELESS_PEER_STOP_AUTH ||
	    context.events[4] != WIRELESS_PEER_FAIL_CLOSED ||
	    auth_start_status != -EIO || auth_cleanup_status != -EBUSY ||
	    interface_cleanup_status != 0 || context.fail_closed_calls != 1 ||
	    context.fail_closed_status != -EBUSY)
		return 1;

	/* If VIF teardown is uncertain, do not stop the authenticator yet. */
	memset(&context, 0, sizeof(context));
	context.auth_start_status = -EIO;
	context.auth_stop_status = 0;
	context.interface_stop_status = -ENODEV;
	status = wireless_restart_peer_restore_run(
		&operations, &context, &auth_start_status,
		&auth_cleanup_status, &interface_cleanup_status);
	if (status != -EIO || context.event_count != 4 ||
	    context.events[0] != WIRELESS_PEER_RESTORE_BAND ||
	    context.events[1] != WIRELESS_PEER_START_AUTH ||
	    context.events[2] != WIRELESS_PEER_STOP_INTERFACES ||
	    context.events[3] != WIRELESS_PEER_FAIL_CLOSED ||
	    context.fail_closed_calls != 1 ||
	    context.fail_closed_status != -ENODEV ||
	    auth_cleanup_status != -ECANCELED ||
	    interface_cleanup_status != -ENODEV)
		return 1;

	/* Interface failure wins and still skips authenticator teardown. */
	memset(&context, 0, sizeof(context));
	context.auth_start_status = -EIO;
	context.auth_stop_status = -EBUSY;
	context.interface_stop_status = -ENODEV;
	status = wireless_restart_peer_restore_run(
		&operations, &context, &auth_start_status,
		&auth_cleanup_status, &interface_cleanup_status);
	if (status != -EIO || context.event_count != 4 ||
	    context.events[2] != WIRELESS_PEER_STOP_INTERFACES ||
	    context.events[3] != WIRELESS_PEER_FAIL_CLOSED ||
	    context.fail_closed_calls != 1 ||
	    context.fail_closed_status != -ENODEV ||
	    auth_cleanup_status != -ECANCELED ||
	    interface_cleanup_status != -ENODEV)
		return 1;

	/* Missing fail-closed recovery must reject the operation before callbacks. */
	memset(&context, 0, sizeof(context));
	incomplete_operations = operations;
	incomplete_operations.fail_closed = NULL;
	if (wireless_restart_peer_restore_run(
			&incomplete_operations, &context, &auth_start_status,
			&auth_cleanup_status, &interface_cleanup_status) != -EINVAL ||
	    context.event_count != 0)
		return 1;

	return wireless_restart_peer_restore_run(
		NULL, &context, &auth_start_status,
		&auth_cleanup_status, &interface_cleanup_status) != -EINVAL;
}



enum wireless_peer_fail_closed_event {
    WIRELESS_PEER_FAIL_CLOSED_STOP_AUTH = 1,
    WIRELESS_PEER_FAIL_CLOSED_STOP_INTERFACES,
    WIRELESS_PEER_FAIL_CLOSED_GUEST_ISOLATION
};

typedef struct wireless_peer_fail_closed_test_context {
    int events[3];
    int event_count;
    int auth_status;
    int interface_status;
    int guest_status;
} wireless_peer_fail_closed_test_context_t;

static int
wireless_peer_fail_closed_test_stop_auth(void *opaque)
{
    wireless_peer_fail_closed_test_context_t *context =
        (wireless_peer_fail_closed_test_context_t *)opaque;
    context->events[context->event_count++] =
        WIRELESS_PEER_FAIL_CLOSED_STOP_AUTH;
    return context->auth_status;
}

static int
wireless_peer_fail_closed_test_stop_interfaces(void *opaque)
{
    wireless_peer_fail_closed_test_context_t *context =
        (wireless_peer_fail_closed_test_context_t *)opaque;
    context->events[context->event_count++] =
        WIRELESS_PEER_FAIL_CLOSED_STOP_INTERFACES;
    return context->interface_status;
}

static int
wireless_peer_fail_closed_test_guest_isolation(void *opaque)
{
    wireless_peer_fail_closed_test_context_t *context =
        (wireless_peer_fail_closed_test_context_t *)opaque;
    context->events[context->event_count++] =
        WIRELESS_PEER_FAIL_CLOSED_GUEST_ISOLATION;
    return context->guest_status;
}

static int
test_dbdc_peer_fail_closed_retries_every_cleanup_stage(void)
{
    static const wireless_restart_peer_fail_closed_ops_t operations = {
        wireless_peer_fail_closed_test_stop_auth,
        wireless_peer_fail_closed_test_stop_interfaces,
        wireless_peer_fail_closed_test_guest_isolation
    };
    wireless_peer_fail_closed_test_context_t context;
    wireless_restart_peer_fail_closed_ops_t incomplete_operations;
    int auth_status, interface_status, guest_status;
    int status;

    /* Stop all interfaces first, then the authenticator, then guest isolation. */
    memset(&context, 0, sizeof(context));
    status = wireless_restart_peer_fail_closed_run(
        &operations, &context, &auth_status, &interface_status, &guest_status);
    if (status != 0 || context.event_count != 3 ||
        context.events[0] != WIRELESS_PEER_FAIL_CLOSED_STOP_INTERFACES ||
        context.events[1] != WIRELESS_PEER_FAIL_CLOSED_STOP_AUTH ||
        context.events[2] != WIRELESS_PEER_FAIL_CLOSED_GUEST_ISOLATION ||
        auth_status != 0 || interface_status != 0 || guest_status != 0)
        return 1;

    /* Once interface-down is confirmed, an authenticator error is still reported. */
    memset(&context, 0, sizeof(context));
    context.auth_status = -EBUSY;
    status = wireless_restart_peer_fail_closed_run(
        &operations, &context, &auth_status, &interface_status, &guest_status);
    if (status != -EBUSY || context.event_count != 3 ||
        context.events[0] != WIRELESS_PEER_FAIL_CLOSED_STOP_INTERFACES ||
        context.events[1] != WIRELESS_PEER_FAIL_CLOSED_STOP_AUTH ||
        context.events[2] != WIRELESS_PEER_FAIL_CLOSED_GUEST_ISOLATION ||
        auth_status != -EBUSY || interface_status != 0 || guest_status != 0)
        return 1;

    /* Never stop the authenticator while a band interface may still be active. */
    memset(&context, 0, sizeof(context));
    context.interface_status = -ENODEV;
    status = wireless_restart_peer_fail_closed_run(
        &operations, &context, &auth_status, &interface_status, &guest_status);
    if (status != -ENODEV || context.event_count != 2 ||
        context.events[0] != WIRELESS_PEER_FAIL_CLOSED_STOP_INTERFACES ||
        context.events[1] != WIRELESS_PEER_FAIL_CLOSED_GUEST_ISOLATION ||
        auth_status != -ECANCELED || interface_status != -ENODEV ||
        guest_status != 0)
        return 1;

    /* Preserve radio-stop failure, skip auth teardown, but still reconcile guests. */
    memset(&context, 0, sizeof(context));
    context.interface_status = -ENODEV;
    context.auth_status = -EBUSY;
    context.guest_status = -EACCES;
    status = wireless_restart_peer_fail_closed_run(
        &operations, &context, &auth_status, &interface_status, &guest_status);
    if (status != -ENODEV || context.event_count != 2 ||
        context.events[0] != WIRELESS_PEER_FAIL_CLOSED_STOP_INTERFACES ||
        context.events[1] != WIRELESS_PEER_FAIL_CLOSED_GUEST_ISOLATION ||
        auth_status != -ECANCELED || interface_status != -ENODEV ||
        guest_status != -EACCES)
        return 1;

    /* Missing mandatory cleanup callbacks must reject before invoking work. */
    memset(&context, 0, sizeof(context));
    incomplete_operations = operations;
    incomplete_operations.stop_interfaces = NULL;
    if (wireless_restart_peer_fail_closed_run(
            &incomplete_operations, &context, &auth_status, &interface_status,
            &guest_status) != -EINVAL || context.event_count != 0)
        return 1;

    return wireless_restart_peer_fail_closed_run(
        NULL, &context, &auth_status, &interface_status, &guest_status) != -EINVAL;
}

enum wireless_restart_restore_failure_event {
    WIRELESS_RESTORE_FAILURE_RESTORE = 1,
    WIRELESS_RESTORE_FAILURE_STOP,
    WIRELESS_RESTORE_FAILURE_STOP_AUTHENTICATOR,
    WIRELESS_RESTORE_FAILURE_FAIL_CLOSED
};

typedef struct wireless_restart_restore_failure_test_context {
    int event_count;
    int events[4];
    int restore_status;
    int stop_status;
    int auth_status;
    int fail_closed_calls;
    int fail_closed_status;
} wireless_restart_restore_failure_test_context_t;

static int
wireless_restore_failure_test_restore(void *opaque)
{
    wireless_restart_restore_failure_test_context_t *context =
        (wireless_restart_restore_failure_test_context_t *)opaque;
    context->events[context->event_count++] =
        WIRELESS_RESTORE_FAILURE_RESTORE;
    return context->restore_status;
}

static int
wireless_restore_failure_test_stop(void *opaque)
{
    wireless_restart_restore_failure_test_context_t *context =
        (wireless_restart_restore_failure_test_context_t *)opaque;
    context->events[context->event_count++] =
        WIRELESS_RESTORE_FAILURE_STOP;
    return context->stop_status;
}

static int
wireless_restore_failure_test_stop_authenticator(void *opaque)
{
    wireless_restart_restore_failure_test_context_t *context =
        (wireless_restart_restore_failure_test_context_t *)opaque;
    context->events[context->event_count++] =
        WIRELESS_RESTORE_FAILURE_STOP_AUTHENTICATOR;
    return context->auth_status;
}

static void
wireless_restore_failure_test_fail_closed(void *opaque, int status)
{
    wireless_restart_restore_failure_test_context_t *context =
        (wireless_restart_restore_failure_test_context_t *)opaque;
    context->events[context->event_count++] =
        WIRELESS_RESTORE_FAILURE_FAIL_CLOSED;
    context->fail_closed_calls++;
    context->fail_closed_status = status;
}


static int
test_auth_start_failure_cleanup_retries_orphaned_daemon(void)
{
    /* Never stop the authenticator before its radio interfaces are down. */
    if (wireless_restart_auth_start_cleanup_authenticator_allowed(-ENODEV) ||
        !wireless_restart_auth_start_cleanup_authenticator_allowed(0))
        return 1;

    /* A band teardown error is the first error and triggers another recovery. */
    if (wireless_restart_auth_start_cleanup_status(-ENODEV, 0) != -ENODEV ||
        !wireless_restart_auth_start_cleanup_requires_fail_closed(-ENODEV, 0))
        return 1;

    /* If band teardown succeeds, an authenticator stop error still retries. */
    if (wireless_restart_auth_start_cleanup_status(0, -EBUSY) != -EBUSY ||
        !wireless_restart_auth_start_cleanup_requires_fail_closed(0, -EBUSY))
        return 1;

    /* Preserve band-stop error precedence if both teardown stages fail. */
    if (wireless_restart_auth_start_cleanup_status(-ENODEV, -EBUSY) != -ENODEV ||
        !wireless_restart_auth_start_cleanup_requires_fail_closed(-ENODEV, -EBUSY))
        return 1;

    if (wireless_restart_auth_start_cleanup_status(0, 0) != 0 ||
        wireless_restart_auth_start_cleanup_requires_fail_closed(0, 0))
        return 1;

    return 0;
}

static int
test_partial_stop_restore_failure_restarts_full_shutdown(void)
{
    static const wireless_restart_restore_failure_ops_t operations = {
        wireless_restore_failure_test_restore,
        wireless_restore_failure_test_stop,
        wireless_restore_failure_test_stop_authenticator,
        wireless_restore_failure_test_fail_closed
    };
    wireless_restart_restore_failure_test_context_t context;
    wireless_restart_restore_failure_ops_t incomplete_operations;
    int cleanup_status;
    int status;

    /* A complete restore keeps the running authenticator and needs no cleanup. */
    memset(&context, 0, sizeof(context));
    context.stop_status = -EIO;
    context.auth_status = -EBUSY;
    cleanup_status = -1;
    status = wireless_restart_restore_after_stop_failure(
        &operations, &context, &cleanup_status);
    if (status != 0 || cleanup_status != 0 || context.event_count != 1 ||
        context.events[0] != WIRELESS_RESTORE_FAILURE_RESTORE ||
        context.fail_closed_calls != 0)
        return 1;

    /* Once all interfaces are confirmed down, stop the authenticator too. */
    memset(&context, 0, sizeof(context));
    context.restore_status = -EACCES;
    context.stop_status = 0;
    status = wireless_restart_restore_after_stop_failure(
        &operations, &context, &cleanup_status);
    if (status != -EACCES || cleanup_status != 0 || context.event_count != 3 ||
        context.events[0] != WIRELESS_RESTORE_FAILURE_RESTORE ||
        context.events[1] != WIRELESS_RESTORE_FAILURE_STOP ||
        context.events[2] != WIRELESS_RESTORE_FAILURE_STOP_AUTHENTICATOR ||
        context.fail_closed_calls != 0)
        return 1;

    /* An authenticator stop failure is retried through the fail-closed path. */
    memset(&context, 0, sizeof(context));
    context.restore_status = -EACCES;
    context.stop_status = 0;
    context.auth_status = -EBUSY;
    status = wireless_restart_restore_after_stop_failure(
        &operations, &context, &cleanup_status);
    if (status != -EACCES || cleanup_status != -EBUSY ||
        context.event_count != 4 ||
        context.events[0] != WIRELESS_RESTORE_FAILURE_RESTORE ||
        context.events[1] != WIRELESS_RESTORE_FAILURE_STOP ||
        context.events[2] != WIRELESS_RESTORE_FAILURE_STOP_AUTHENTICATOR ||
        context.events[3] != WIRELESS_RESTORE_FAILURE_FAIL_CLOSED ||
        context.fail_closed_calls != 1 ||
        context.fail_closed_status != -EBUSY)
        return 1;

    /* If the full shutdown is uncertain, do not stop auth before retry. */
    memset(&context, 0, sizeof(context));
    context.restore_status = -EACCES;
    context.stop_status = -ENODEV;
    status = wireless_restart_restore_after_stop_failure(
        &operations, &context, &cleanup_status);
    if (status != -EACCES || cleanup_status != -ENODEV ||
        context.event_count != 3 ||
        context.events[0] != WIRELESS_RESTORE_FAILURE_RESTORE ||
        context.events[1] != WIRELESS_RESTORE_FAILURE_STOP ||
        context.events[2] != WIRELESS_RESTORE_FAILURE_FAIL_CLOSED ||
        context.fail_closed_calls != 1 ||
        context.fail_closed_status != -ENODEV)
        return 1;

    /* Never begin recovery unless every mandatory callback is supplied. */
    memset(&context, 0, sizeof(context));
    incomplete_operations = operations;
    incomplete_operations.stop_authenticator = NULL;
    if (wireless_restart_restore_after_stop_failure(
            &incomplete_operations, &context, &cleanup_status) != -EINVAL ||
        context.event_count != 0)
        return 1;

    incomplete_operations = operations;
    incomplete_operations.fail_closed = NULL;
    if (wireless_restart_restore_after_stop_failure(
            &incomplete_operations, &context, &cleanup_status) != -EINVAL ||
        context.event_count != 0)
        return 1;

    return wireless_restart_restore_after_stop_failure(
        NULL, &context, &cleanup_status) != -EINVAL;
}


static int
test_startup_failure_stop_retry_requires_confirmed_shutdown(void)
{
    if (wireless_restart_stop_retry_status(0, 0) != 0)
        return 1;
    if (wireless_restart_stop_retry_status(-EIO, 0) != 0)
        return 1;
    if (wireless_restart_stop_retry_status(-EBUSY, -ENODEV) != -EBUSY)
        return 1;
    if (wireless_restart_stop_retry_status(0, -EACCES) != -EACCES)
        return 1;

    return 0;
}


static int
test_boot_auth_rollback_uses_confirmed_radio_stop_retry(void)
{
    int retry_status;

    /* A second full-band stop that succeeds confirms the boot rollback. */
    retry_status = wireless_restart_stop_retry_status(-EBUSY, 0);
    if (retry_status != 0 ||
        wireless_auth_start_rollback_status(-EACCES, 0, retry_status) != 0)
        return 1;

    /* If both stops fail, preserve the first radio cleanup error. */
    retry_status = wireless_restart_stop_retry_status(-EBUSY, -ENODEV);
    if (retry_status != -EBUSY ||
        wireless_auth_start_rollback_status(-EACCES, 0, retry_status) != -EBUSY)
        return 1;

    /* An unconfirmed radio-down result outranks skipped authenticator cleanup. */
    if (wireless_auth_start_rollback_status(
            -EACCES, -ECANCELED, retry_status) != -EBUSY)
        return 1;

    /* Once every radio interface is confirmed down, auth-stop failure is fatal. */
    return wireless_auth_start_rollback_status(
        -EACCES, -EPERM, 0) != -EPERM;
}

static int
test_system_status_preserves_wait_status_and_errno(void)
{
    if (wireless_restart_system_status(0, EACCES) != 0)
        return 1;
    if (wireless_restart_system_status(256, EACCES) != 256)
        return 1;
    if (wireless_restart_system_status(-1, EACCES) != -EACCES)
        return 1;
    if (wireless_restart_system_status(-1, 0) != -EIO)
        return 1;

    if (wireless_restart_system_failure_errno(0, EACCES) != 0)
        return 1;
    if (wireless_restart_system_failure_errno(-1, EACCES) != EACCES)
        return 1;
    if (wireless_restart_system_failure_errno(-1, 0) != EIO)
        return 1;
    if (wireless_restart_system_failure_errno(256, EACCES) != EIO)
        return 1;

    return 0;
}

static int
test_extreme_negative_status_maps_to_eio(void)
{
    if (wireless_restart_apcli_snapshot_operation_status(INT_MIN, EACCES) != EIO)
        return 1;
    if (wireless_restart_failure_status(INT_MIN, EACCES) != -EIO)
        return 1;
    if (wireless_restart_failure_errno(INT_MIN, EACCES) != EIO)
        return 1;
    if (wireless_restart_first_failure_errno(0, INT_MIN, EACCES) != EIO)
        return 1;

    return 0;
}

static int
test_stop_failure_errno_is_normalized_before_recovery(void)
{
    if (wireless_restart_failure_errno(-ENOSPC, EACCES) != ENOSPC)
        return 1;
    if (wireless_restart_failure_errno(EACCES, ENOSPC) != EACCES)
        return 1;
    if (wireless_restart_failure_errno(-1, ENOTTY) != ENOTTY)
        return 1;
    if (wireless_restart_failure_errno(-1, 0) != EIO)
        return 1;
    if (wireless_restart_failure_errno(0, EACCES) != 0)
        return 1;

    return 0;
}

static int
test_first_failure_errno_is_not_replaced_by_later_cleanup(void)
{
    if (wireless_restart_first_failure_errno(0, -ENOSPC, 0) != ENOSPC)
        return 1;
    if (wireless_restart_first_failure_errno(ENOSPC, -EACCES, EACCES) != ENOSPC)
        return 1;
    if (wireless_restart_first_failure_errno(0, -1, 0) != EIO)
        return 1;
    if (wireless_restart_first_failure_errno(0, 0, EACCES) != 0)
        return 1;

    return 0;
}

static int
test_startup_retry_errno_follows_selected_stop(void)
{
    return wireless_restart_stop_retry_errno(
               -EBUSY, ENODEV, -EIO, EACCES) == ENODEV &&
           wireless_restart_stop_retry_errno(
               -EBUSY, ENODEV, 0, EACCES) == 0 &&
           wireless_restart_stop_retry_errno(
               0, ENODEV, -EACCES, EIO) == EIO ? 0 : 1;
}

typedef struct wireless_start_snapshot_test_context {
    int active, event_count, events[10];
    int begin_status, wl_status, rt_status, ap_status;
    int wl_radio_status, rt_radio_status;
    int wl_apcli_status, rt_apcli_status, end_status;
    int wl_mode, rt_mode, is_ap_mode;
    int wl_radio_on, rt_radio_on;
    int wl_ssid_configured, wl_is_wisp, wl_sta_auto;
    int rt_ssid_configured, rt_is_wisp, rt_sta_auto;
} wireless_start_snapshot_test_context_t;

static int
wireless_start_snapshot_test_begin(void *opaque)
{
    wireless_start_snapshot_test_context_t *context =
        (wireless_start_snapshot_test_context_t *)opaque;
    if (!context || context->event_count >= 10)
        return EINVAL;
    context->events[context->event_count++] = 1;
    if (context->begin_status)
        return context->begin_status;
    context->active = 1;
    return 0;
}

static int
wireless_start_snapshot_test_read_mode(void *opaque, const char *name,
                                       int *value)
{
    wireless_start_snapshot_test_context_t *context =
        (wireless_start_snapshot_test_context_t *)opaque;
    int event, mode;
    if (!context || !context->active || !name || !value ||
        context->event_count >= 10)
        return EINVAL;
    if (strcmp(name, "wl_mode_x") == 0) {
        event = 2;
        mode = context->wl_mode;
    } else if (strcmp(name, "rt_mode_x") == 0) {
        event = 3;
        mode = context->rt_mode;
    } else {
        return EINVAL;
    }
    context->events[context->event_count++] = event;
    if (event == 2 && context->wl_status)
        return context->wl_status;
    if (event == 3 && context->rt_status)
        return context->rt_status;
    if (mode < 0 || mode > 4)
        return EINVAL;
    *value = mode;
    return 0;
}

static int
wireless_start_snapshot_test_read_ap_mode(void *opaque, int *is_ap_mode)
{
    wireless_start_snapshot_test_context_t *context =
        (wireless_start_snapshot_test_context_t *)opaque;
    if (!context || !context->active || !is_ap_mode ||
        context->event_count >= 10)
        return EINVAL;
    context->events[context->event_count++] = 4;
    if (context->ap_status)
        return context->ap_status;
    *is_ap_mode = context->is_ap_mode;
    return 0;
}

static int
wireless_start_snapshot_test_read_radio(void *opaque, int is_5g,
                                        int *radio_on)
{
    wireless_start_snapshot_test_context_t *context =
        (wireless_start_snapshot_test_context_t *)opaque;
    int event, status, value;

    if (!context || !context->active || !radio_on ||
        (is_5g != 0 && is_5g != 1) ||
        context->event_count >= 10)
        return EINVAL;
    event = is_5g ? 8 : 9;
    context->events[context->event_count++] = event;
    status = is_5g ? context->wl_radio_status :
                     context->rt_radio_status;
    if (status)
        return status;
    value = is_5g ? context->wl_radio_on : context->rt_radio_on;
    if (value != 0 && value != 1)
        return EINVAL;
    *radio_on = value;
    return 0;
}

static int
wireless_start_snapshot_test_read_apcli(
    void *opaque, int is_5g, int radio_on, int check_ap_mode,
    int mode_x, int is_ap_mode,
    wireless_restart_apcli_start_snapshot_t *snapshot)
{
    wireless_start_snapshot_test_context_t *context =
        (wireless_start_snapshot_test_context_t *)opaque;
    int event, ssid_configured, is_wisp, sta_auto;
    if (!context || !context->active || !snapshot ||
        (is_5g != 0 && is_5g != 1) ||
        (radio_on != 0 && radio_on != 1) ||
        (check_ap_mode != 0 && check_ap_mode != 1) ||
        (is_ap_mode != 0 && is_ap_mode != 1) ||
        context->event_count >= 10)
        return EINVAL;
    event = is_5g ? 5 : 6;
    context->events[context->event_count++] = event;
    if (is_5g && context->wl_apcli_status)
        return context->wl_apcli_status;
    if (!is_5g && context->rt_apcli_status)
        return context->rt_apcli_status;

    wireless_restart_apcli_start_snapshot_reset(snapshot);
    snapshot->mode_x = mode_x;
    if (radio_on && (mode_x == 3 || mode_x == 4)) {
        ssid_configured = is_5g ?
            context->wl_ssid_configured : context->rt_ssid_configured;
        is_wisp = is_5g ? context->wl_is_wisp : context->rt_is_wisp;
        sta_auto = is_5g ? context->wl_sta_auto : context->rt_sta_auto;
        snapshot->ssid_configured = ssid_configured;
        if (ssid_configured) {
            snapshot->is_wisp = is_wisp;
            if (check_ap_mode) {
                snapshot->sta_auto = sta_auto;
                if (is_wisp)
                    snapshot->is_ap_mode = is_ap_mode;
            }
        }
    }
    snapshot->valid = 1;
    return 0;
}

static int
wireless_start_snapshot_test_end(void *opaque)
{
    wireless_start_snapshot_test_context_t *context =
        (wireless_start_snapshot_test_context_t *)opaque;
    if (!context || !context->active || context->event_count >= 10)
        return EINVAL;
    context->events[context->event_count++] = 7;
    context->active = 0;
    return context->end_status;
}

static const wireless_restart_start_snapshot_ops_t
wireless_start_snapshot_test_ops = {
    wireless_start_snapshot_test_begin,
    wireless_start_snapshot_test_read_mode,
    wireless_start_snapshot_test_read_ap_mode,
    wireless_start_snapshot_test_read_radio,
    wireless_start_snapshot_test_read_apcli,
    wireless_start_snapshot_test_end
};

static int
wireless_start_snapshot_test_read_with_targets(
    wireless_start_snapshot_test_context_t *context, int include_5g,
    int resolve_wl_radio_target, int resolve_rt_radio_target,
    int *wl_radio_on, int *rt_radio_on, int rt_check_ap_mode,
    int *wl_mode, int *rt_mode, int *is_ap_mode,
    wireless_restart_apcli_start_snapshot_t *wl_apcli,
    wireless_restart_apcli_start_snapshot_t *rt_apcli)
{
    return wireless_restart_start_snapshot_read(
        &wireless_start_snapshot_test_ops, context, include_5g,
        resolve_wl_radio_target, resolve_rt_radio_target,
        wl_radio_on, rt_radio_on, rt_check_ap_mode,
        wl_mode, rt_mode, is_ap_mode, wl_apcli, rt_apcli);
}

static int
wireless_start_snapshot_test_read(
    wireless_start_snapshot_test_context_t *context, int include_5g,
    int wl_radio_on, int rt_radio_on, int rt_check_ap_mode,
    int *wl_mode, int *rt_mode, int *is_ap_mode,
    wireless_restart_apcli_start_snapshot_t *wl_apcli,
    wireless_restart_apcli_start_snapshot_t *rt_apcli)
{
    int captured_wl_radio_on = wl_radio_on;
    int captured_rt_radio_on = rt_radio_on;

    return wireless_start_snapshot_test_read_with_targets(
        context, include_5g, 0, 0,
        &captured_wl_radio_on, &captured_rt_radio_on, rt_check_ap_mode,
        wl_mode, rt_mode, is_ap_mode, wl_apcli, rt_apcli);
}

static int
test_start_snapshot_reads_both_bands_and_apcli_selectors_in_one_transaction(void)
{
    wireless_start_snapshot_test_context_t context;
    wireless_restart_apcli_start_snapshot_t wl_apcli, rt_apcli;
    int wl_mode = 9, rt_mode = 9, is_ap_mode = 9;

    memset(&context, 0, sizeof(context));
    context.wl_mode = 3;
    context.rt_mode = 4;
    context.is_ap_mode = 1;
    context.wl_ssid_configured = 1;
    context.wl_is_wisp = 1;
    context.wl_sta_auto = 1;
    context.rt_ssid_configured = 1;
    context.rt_is_wisp = 0;
    context.rt_sta_auto = 1;
    if (wireless_start_snapshot_test_read(
            &context, 1, 1, 1, 1, &wl_mode, &rt_mode, &is_ap_mode,
            &wl_apcli, &rt_apcli) != 0)
        return 1;
    if (context.active || context.event_count != 7 ||
        context.events[0] != 1 || context.events[1] != 2 ||
        context.events[2] != 3 || context.events[3] != 4 ||
        context.events[4] != 5 || context.events[5] != 6 ||
        context.events[6] != 7)
        return 1;
    return wl_mode != 3 || rt_mode != 4 || is_ap_mode != 1 ||
           wl_apcli.valid != 1 || wl_apcli.mode_x != wl_mode ||
           wl_apcli.ssid_configured != 1 || wl_apcli.is_wisp != 1 ||
           wl_apcli.is_ap_mode != 1 || wl_apcli.sta_auto != 1 ||
           rt_apcli.valid != 1 || rt_apcli.mode_x != rt_mode ||
           rt_apcli.ssid_configured != 1 || rt_apcli.is_wisp != 0 ||
           rt_apcli.is_ap_mode != 0 || rt_apcli.sta_auto != 1;
}

static int
test_start_snapshot_skips_missing_5g_band(void)
{
    wireless_start_snapshot_test_context_t context;
    wireless_restart_apcli_start_snapshot_t wl_apcli, rt_apcli;
    int wl_mode = 9, rt_mode = 9, is_ap_mode = 9;

    memset(&context, 0, sizeof(context));
    context.rt_mode = 4;
    context.rt_ssid_configured = 1;
    context.rt_is_wisp = 1;
    context.rt_sta_auto = 1;
    if (wireless_start_snapshot_test_read(
            &context, 0, 0, 1, 1, &wl_mode, &rt_mode, &is_ap_mode,
            &wl_apcli, &rt_apcli) != 0)
        return 1;
    if (context.active || context.event_count != 5 ||
        context.events[0] != 1 || context.events[1] != 3 ||
        context.events[2] != 4 || context.events[3] != 6 ||
        context.events[4] != 7)
        return 1;
    return wl_mode != 0 || rt_mode != 4 || is_ap_mode != 0 ||
           wl_apcli.valid != 0 || rt_apcli.valid != 1 ||
           rt_apcli.mode_x != 4 || rt_apcli.ssid_configured != 1 ||
           rt_apcli.is_wisp != 1 || rt_apcli.is_ap_mode != 0 ||
           rt_apcli.sta_auto != 1;
}

static int
test_start_snapshot_read_failure_closes_and_discards_all_values(void)
{
    wireless_start_snapshot_test_context_t context;
    wireless_restart_apcli_start_snapshot_t wl_apcli, rt_apcli;
    int wl_mode = 9, rt_mode = 9, is_ap_mode = 9;

    memset(&context, 0, sizeof(context));
    context.wl_mode = 1;
    context.rt_status = EACCES;
    context.end_status = EPERM;
    if (wireless_start_snapshot_test_read(
            &context, 1, 1, 1, 1, &wl_mode, &rt_mode, &is_ap_mode,
            &wl_apcli, &rt_apcli) != EACCES)
        return 1;
    return context.active || context.event_count != 4 ||
           context.events[3] != 7 || wl_mode != 0 || rt_mode != 0 ||
           is_ap_mode != 0 || wl_apcli.valid != 0 || rt_apcli.valid != 0;
}

static int
test_start_snapshot_apcli_read_failure_closes_and_discards_all_values(void)
{
    wireless_start_snapshot_test_context_t context;
    wireless_restart_apcli_start_snapshot_t wl_apcli, rt_apcli;
    int wl_mode = 9, rt_mode = 9, is_ap_mode = 9;

    memset(&context, 0, sizeof(context));
    context.wl_mode = 3;
    context.rt_mode = 2;
    context.is_ap_mode = 1;
    context.wl_apcli_status = EACCES;
    if (wireless_start_snapshot_test_read(
            &context, 1, 1, 1, 1, &wl_mode, &rt_mode, &is_ap_mode,
            &wl_apcli, &rt_apcli) != EACCES)
        return 1;
    return context.active || context.event_count != 6 ||
           context.events[5] != 7 || wl_mode != 0 || rt_mode != 0 ||
           is_ap_mode != 0 || wl_apcli.valid != 0 || rt_apcli.valid != 0;
}

static int
test_start_snapshot_close_failure_discards_all_values(void)
{
    wireless_start_snapshot_test_context_t context;
    wireless_restart_apcli_start_snapshot_t wl_apcli, rt_apcli;
    int wl_mode = 9, rt_mode = 9, is_ap_mode = 9;

    memset(&context, 0, sizeof(context));
    context.wl_mode = 1;
    context.rt_mode = 2;
    context.end_status = EIO;
    if (wireless_start_snapshot_test_read(
            &context, 1, 1, 1, 1, &wl_mode, &rt_mode, &is_ap_mode,
            &wl_apcli, &rt_apcli) != EIO)
        return 1;
    return context.active || context.event_count != 7 ||
           wl_mode != 0 || rt_mode != 0 || is_ap_mode != 0 ||
           wl_apcli.valid != 0 || rt_apcli.valid != 0;
}

static int
test_start_snapshot_rejects_invalid_mode_before_apcli_reads(void)
{
    wireless_start_snapshot_test_context_t context;
    wireless_restart_apcli_start_snapshot_t wl_apcli, rt_apcli;
    int wl_mode = 9, rt_mode = 9, is_ap_mode = 9;

    memset(&context, 0, sizeof(context));
    context.wl_mode = 5;
    context.rt_mode = 2;
    if (wireless_start_snapshot_test_read(
            &context, 1, 1, 1, 1, &wl_mode, &rt_mode, &is_ap_mode,
            &wl_apcli, &rt_apcli) != EINVAL)
        return 1;
    return context.active || context.event_count != 3 ||
           context.events[2] != 7 || wl_mode != 0 || rt_mode != 0 ||
           is_ap_mode != 0 || wl_apcli.valid != 0 || rt_apcli.valid != 0;
}

static int
test_start_snapshot_reads_scheduled_radio_targets_before_apcli_in_one_transaction(void)
{
    wireless_start_snapshot_test_context_t context;
    wireless_restart_apcli_start_snapshot_t wl_apcli, rt_apcli;
    int wl_radio_on = 1, rt_radio_on = 1;
    int wl_mode = 9, rt_mode = 9, is_ap_mode = 9;

    memset(&context, 0, sizeof(context));
    context.wl_mode = 3;
    context.rt_mode = 4;
    context.is_ap_mode = 1;
    context.wl_radio_on = 0;
    context.rt_radio_on = 1;
    context.rt_ssid_configured = 1;
    context.rt_is_wisp = 1;
    context.rt_sta_auto = 1;
    if (wireless_start_snapshot_test_read_with_targets(
            &context, 1, 1, 1, &wl_radio_on, &rt_radio_on, 1,
            &wl_mode, &rt_mode, &is_ap_mode, &wl_apcli, &rt_apcli) != 0)
        return 1;
    if (context.active || context.event_count != 9 ||
        context.events[0] != 1 || context.events[1] != 2 ||
        context.events[2] != 3 || context.events[3] != 4 ||
        context.events[4] != 8 || context.events[5] != 9 ||
        context.events[6] != 5 || context.events[7] != 6 ||
        context.events[8] != 7)
        return 1;
    return wl_radio_on != 0 || rt_radio_on != 1 ||
           wl_mode != 3 || rt_mode != 4 || is_ap_mode != 1 ||
           wl_apcli.valid != 1 || wl_apcli.mode_x != 3 ||
           wl_apcli.ssid_configured != 0 ||
           rt_apcli.valid != 1 || rt_apcli.mode_x != 4 ||
           rt_apcli.ssid_configured != 1 || rt_apcli.is_wisp != 1 ||
           rt_apcli.is_ap_mode != 1 || rt_apcli.sta_auto != 1;
}

static int
test_start_snapshot_radio_target_read_failure_closes_and_discards_all_values(void)
{
    wireless_start_snapshot_test_context_t context;
    wireless_restart_apcli_start_snapshot_t wl_apcli, rt_apcli;
    int wl_radio_on = 1, rt_radio_on = 1;
    int wl_mode = 9, rt_mode = 9, is_ap_mode = 9;

    memset(&context, 0, sizeof(context));
    context.wl_mode = 3;
    context.rt_mode = 4;
    context.is_ap_mode = 1;
    context.wl_radio_status = EACCES;
    if (wireless_start_snapshot_test_read_with_targets(
            &context, 1, 1, 1, &wl_radio_on, &rt_radio_on, 1,
            &wl_mode, &rt_mode, &is_ap_mode, &wl_apcli, &rt_apcli) != EACCES)
        return 1;
    return context.active || context.event_count != 6 ||
           context.events[4] != 8 || context.events[5] != 7 ||
           wl_radio_on != 0 || rt_radio_on != 0 ||
           wl_mode != 0 || rt_mode != 0 || is_ap_mode != 0 ||
           wl_apcli.valid != 0 || rt_apcli.valid != 0;
}

static int
test_preloaded_apcli_snapshot_is_validated_before_start(void)
{
    wireless_restart_apcli_start_snapshot_t snapshot;
    int mode = 9, ssid = 9, wisp = 9, ap_mode = 9, sta_auto = 9;

    memset(&snapshot, 0, sizeof(snapshot));
    snapshot.valid = 1;
    snapshot.mode_x = 3;
    snapshot.ssid_configured = 1;
    snapshot.is_wisp = 1;
    snapshot.is_ap_mode = 1;
    snapshot.sta_auto = 3;
    if (wireless_restart_apcli_start_snapshot_copy(
            &snapshot, 3, 1, 1, &mode, &ssid, &wisp, &ap_mode,
            &sta_auto) != 0)
        return 1;
    if (mode != 3 || ssid != 1 || wisp != 1 || ap_mode != 1 ||
        sta_auto != 3)
        return 1;

    if (wireless_restart_apcli_start_snapshot_copy(
            &snapshot, 4, 1, 1, &mode, &ssid, &wisp, &ap_mode,
            &sta_auto) != EINVAL ||
        mode != 0 || ssid != 0 || wisp != 0 || ap_mode != 0 ||
        sta_auto != 0)
        return 1;

    if (wireless_restart_apcli_start_snapshot_copy(
            &snapshot, 3, 1, 0, &mode, &ssid, &wisp, &ap_mode,
            &sta_auto) != EINVAL)
        return 1;
    return mode != 0 || ssid != 0 || wisp != 0 || ap_mode != 0 ||
           sta_auto != 0;
}

static int
test_start_snapshot_begin_failure_does_not_close_unopened_transaction(void)
{
    wireless_start_snapshot_test_context_t context;
    wireless_restart_apcli_start_snapshot_t wl_apcli, rt_apcli;
    int wl_mode = 9, rt_mode = 9, is_ap_mode = 9;

    memset(&context, 0, sizeof(context));
    memset(&wl_apcli, 0xa5, sizeof(wl_apcli));
    memset(&rt_apcli, 0xa5, sizeof(rt_apcli));
    context.begin_status = EACCES;
    if (wireless_start_snapshot_test_read(
            &context, 1, 1, 1, 1, &wl_mode, &rt_mode, &is_ap_mode,
            &wl_apcli, &rt_apcli) != EACCES)
        return 1;
    return context.active || context.event_count != 1 ||
           context.events[0] != 1 || wl_mode != 0 || rt_mode != 0 ||
           is_ap_mode != 0 || wl_apcli.valid != 0 || wl_apcli.mode_x != 0 ||
           wl_apcli.ssid_configured != 0 || wl_apcli.is_wisp != 0 ||
           wl_apcli.is_ap_mode != 0 || wl_apcli.sta_auto != 0 ||
           rt_apcli.valid != 0 || rt_apcli.mode_x != 0 ||
           rt_apcli.ssid_configured != 0 || rt_apcli.is_wisp != 0 ||
           rt_apcli.is_ap_mode != 0 || rt_apcli.sta_auto != 0;
}

static int
test_start_snapshot_mii_skips_router_only_apcli_fields(void)
{
    wireless_start_snapshot_test_context_t context;
    wireless_restart_apcli_start_snapshot_t wl_apcli, rt_apcli;
    int wl_mode = 9, rt_mode = 9, is_ap_mode = 9;

    memset(&context, 0, sizeof(context));
    context.wl_mode = 3;
    context.rt_mode = 4;
    context.is_ap_mode = 1;
    context.rt_ssid_configured = 1;
    context.rt_is_wisp = 1;
    context.rt_sta_auto = 7;
    if (wireless_start_snapshot_test_read(
            &context, 1, 0, 1, 0, &wl_mode, &rt_mode, &is_ap_mode,
            &wl_apcli, &rt_apcli) != 0)
        return 1;
    return context.active || context.event_count != 7 ||
           wl_mode != 3 || rt_mode != 4 || is_ap_mode != 1 ||
           wl_apcli.valid != 1 || wl_apcli.ssid_configured != 0 ||
           rt_apcli.valid != 1 || rt_apcli.mode_x != 4 ||
           rt_apcli.ssid_configured != 1 || rt_apcli.is_wisp != 1 ||
           rt_apcli.is_ap_mode != 0 || rt_apcli.sta_auto != 0;
}

int
main(void)
{
    if (test_start_snapshot_reads_both_bands_and_apcli_selectors_in_one_transaction() ||
        test_start_snapshot_skips_missing_5g_band() ||
        test_start_snapshot_read_failure_closes_and_discards_all_values() ||
        test_start_snapshot_close_failure_discards_all_values() ||
        test_start_snapshot_apcli_read_failure_closes_and_discards_all_values() ||
        test_start_snapshot_rejects_invalid_mode_before_apcli_reads() ||
        test_preloaded_apcli_snapshot_is_validated_before_start() ||
        test_start_snapshot_begin_failure_does_not_close_unopened_transaction() ||
        test_start_snapshot_mii_skips_router_only_apcli_fields() ||
        test_start_snapshot_reads_scheduled_radio_targets_before_apcli_in_one_transaction() ||
        test_start_snapshot_radio_target_read_failure_closes_and_discards_all_values() ||
        test_system_status_preserves_wait_status_and_errno() ||
        test_extreme_negative_status_maps_to_eio() ||
        test_stop_failure_errno_is_normalized_before_recovery() ||
        test_first_failure_errno_is_not_replaced_by_later_cleanup() ||
        test_no_reload_skips_generator() ||
        test_reload_generates_once_before_caller_continues() ||
        test_generation_failure_is_propagated() ||
        test_missing_generator_fails_closed() ||
        test_nonnegative_generator_status_is_preserved() ||
        test_reload_marker_is_written_only_when_requested() ||
        test_reload_marker_write_failure_is_propagated() ||
        test_marker_failure_is_reported_without_suppressing_radio_recovery() ||
        test_marker_failure_remains_primary_on_later_start_failure() ||
        test_reload_marker_rejects_missing_writer_or_name() ||
        test_apcli_snapshot_reads_mode_wisp_and_man_in_one_transaction() ||
        test_apcli_snapshot_skips_router_only_reads_in_ap_mode() ||
        test_apcli_snapshot_preserves_read_error_when_release_also_fails() ||
        test_apcli_snapshot_invalidates_values_on_close_failure() ||
        test_apcli_snapshot_begin_failure_does_not_read_or_release() ||
        test_apcli_snapshot_rejects_invalid_mode_before_wisp_reads() ||
        test_apcli_wan_action_stops_unavailable_selected_radio() ||
        test_apcli_wan_reconnect_tracks_both_restarted_dbdc_bands() ||
        test_stop_failure_recovery_attempts_every_interface() ||
        test_stop_failure_rollback_preserves_restore_and_isolation_errors() ||
        test_authenticator_stop_requires_absent_postcondition() ||
        test_authenticator_stop_failure_triggers_guest_fail_closed() ||
        test_rollback_status_preserves_chronological_first_error() ||
        test_authenticator_stop_failure_never_restores_unconfirmed_band() ||
        test_dbdc_peer_restore_runs_auth_and_preserves_restore_error() ||
        test_dbdc_peer_fail_closed_retries_every_cleanup_stage() ||
        test_auth_start_failure_cleanup_retries_orphaned_daemon() ||
        test_partial_stop_restore_failure_restarts_full_shutdown() ||
        test_startup_failure_stop_retry_requires_confirmed_shutdown() ||
        test_startup_retry_errno_follows_selected_stop() ||
        test_boot_auth_rollback_uses_confirmed_radio_stop_retry()) {
        fprintf(stderr, "Wireless restart preflight regression: FAIL\n");
        return 1;
    }

    printf("Wireless restart config preflight preserves active radios on generation failure: PASS\n");
    return 0;
}
