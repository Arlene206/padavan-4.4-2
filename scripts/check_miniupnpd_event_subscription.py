#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(".")
BASE = ROOT / "trunk/user/miniupnpd/miniupnpd-2.x"
events = (BASE / "upnpevents.c").read_text()
MAIN = (BASE / "miniupnpd.c").read_text()
EVENTS_HEADER = (BASE / "upnpevents.h").read_text()
http = (BASE / "upnphttp.c").read_text()
policy = (BASE / "miniupnpd_event_subscription_policy.h").read_text()
timeout_policy = (BASE / "miniupnpd_event_timeout_policy.h").read_text()
test = (BASE / "tests/miniupnpd_event_subscription_policy_test.c").read_text()
workflow = (ROOT / ".github/workflows/miniupnpd-event-subscriber-stability.yml").read_text()
linux_makefile = (BASE / "Makefile.linux").read_text()
nft_makefile = (BASE / "Makefile.linux_nft").read_text()


def body(text, signature):
    start = text.index(signature)
    brace = text.index("{", start)
    depth = 0
    for index in range(brace, len(text)):
        if text[index] == "{":
            depth += 1
        elif text[index] == "}":
            depth -= 1
            if depth == 0:
                return text[brace + 1:index]
    raise AssertionError("unterminated function: " + signature)


add = body(events, "upnpevents_addSubscriber(")
notify_create = body(events, "static void\nupnp_event_create_notify(struct subscriber * sub)\n{")
event_select = body(events, "void upnpevents_selectfds(")
event_process = body(events, "void upnpevents_processfds(")
subscribe_start = http.index("ProcessHTTPSubscribe_upnphttp(struct upnphttp * h, const char * path)")
subscribe_end = http.index("ProcessHTTPUnSubscribe_upnphttp(", subscribe_start)
subscribe = http[subscribe_start:subscribe_end]

assert '#include "miniupnpd_event_subscription_policy.h"' in events
assert "MINIUPNPD_EVENT_MAX_SUBSCRIBERS 32U" in policy
assert "miniupnpd_event_subscription_deadline_expired" in policy
assert "return current_count < MINIUPNPD_EVENT_MAX_SUBSCRIBERS;" in policy
assert "size_t subscriber_count = 0;" in add
assert "for (current = subscriberlist.lh_first" in add
assert "miniupnpd_event_subscriber_has_capacity(subscriber_count)" in add
assert add.index("miniupnpd_event_subscriber_has_capacity") < add.index("newSubscriber(")
assert "maximum event subscribers" in add
assert "if(sid)" in subscribe
assert "BuildResp_upnphttp(h, 0, 0);" in subscribe
assert "BuildResp2_upnphttp(h, 503, \"Service Unavailable\", NULL, 0);" in subscribe
assert subscribe.index("if(sid)") < subscribe.index("BuildResp2_upnphttp(h, 503")
assert "FLAG_TIMEOUT | FLAG_SID" in subscribe
assert "h->respflags = 0;" in subscribe
for makefile in (linux_makefile, nft_makefile):
    assert "upnpevents.o: upnppermissions.h miniupnpdtypes.h upnpdescgen.h upnputils.h miniupnpd_event_subscription_policy.h" in makefile

for token in (
    "test_notification_deadline_wakes_select_and_expires_stalled_clients",
    "miniupnpd_event_notify_deadline_expired",
    "miniupnpd_event_notify_limit_select_timeout",
    "MINIUPNPD_EVENT_NOTIFY_TIMEOUT_SECONDS == 3",
    "test_subscriber_capacity_boundaries",
    "test_subscriber_cleanup_ignores_clock_failure",
    "MINIUPNPD_EVENT_MAX_SUBSCRIBERS - 1U",
    "MINIUPNPD_EVENT_MAX_SUBSCRIBERS + 1U",
):
    assert token in test


timeout_parser = body(http, "ParseHttpHeaders(struct upnphttp * h)")
add_body = body(events, "upnpevents_addSubscriber(")
renew_body = body(events, "upnpevents_renewSubscription(")
assert '#include "miniupnpd_event_timeout_policy.h"' in http
assert '#include "miniupnpd_event_timeout_policy.h"' in events
assert "int timeout_seen = 0;" in timeout_parser
assert "if (colon != line + 7 || timeout_seen)" in timeout_parser
assert "value_end < h->req_buf + h->req_contentoff" in timeout_parser
assert "miniupnpd_event_timeout_parse(" in timeout_parser
assert "h->req_Timeout = parsed_timeout;" in timeout_parser
assert "atoi(p+7)" not in timeout_parser
assert 'BuildResp2_upnphttp(h, 400, "Bad Request", NULL, 0);' in http
assert "miniupnpd_event_timeout_parse(" in timeout_policy
assert 'strncasecmp(value + first, "infinite", 8U)' in timeout_policy
assert "parsed > ((unsigned long)INT_MAX - (unsigned long)digit) / 10UL" in timeout_policy
assert "miniupnpd_event_timeout_deadline_for_limit(" in timeout_policy
assert "miniupnpd_event_time_t_max()" in timeout_policy
assert "miniupnpd_event_timeout_deadline(" in add_body
assert "tmp->timeout = timeout_deadline;" in add_body
assert "miniupnpd_event_timeout_deadline(" in renew_body
assert "time_t deadline;" in events
assert "MINIUPNPD_EVENT_NOTIFY_TIMEOUT_SECONDS 3" in policy
assert "miniupnpd_event_timeout_deadline(" in notify_create
assert "time(NULL)" in notify_create and "&obj->deadline" in notify_create
assert "miniupnpd_event_notify_limit_select_timeout(timeout, now," in event_select
assert "obj->deadline" in event_select
assert "miniupnpd_event_notify_deadline_expired(notify_now, obj->deadline)" in event_process
assert 'event callback notification timed out' in event_process
assert "obj->state = EError;" in event_process
assert "upnpevents_selectfds(&readset, &writeset, &max_fd, &timeout);" in MAIN
assert "struct timeval *timeout" in EVENTS_HEADER
assert "upnpevents_selectfds(fd_set *readset, fd_set *writeset," in EVENTS_HEADER
assert "sub->timeout = timeout_deadline;" in renew_body
assert "miniupnpd_event_time_is_valid(now)" in timeout_policy
assert timeout_policy.index("miniupnpd_event_time_is_valid(time_t now)") < timeout_policy.index("miniupnpd_event_timeout_deadline_for_limit(")
assert "miniupnpd_event_time_is_valid((time_t)-1)" in test
assert "test_event_clock_failure_sentinel_is_rejected" in test
strict_renewal = renew_body.split("#ifdef UPNP_STRICT", 1)[1].split("#else", 1)[0]
assert "timeout_now = time(NULL);" in strict_renewal
assert "miniupnpd_event_time_is_valid(timeout_now)" in strict_renewal
assert "timeout_now > sub->timeout" in strict_renewal
assert "time(NULL) > sub->timeout" not in renew_body
assert "miniupnpd_event_subscription_deadline_expired(curtime, sub->timeout)" in event_process
assert "curtime > sub->timeout" not in event_process

assert "time(NULL) + timeout" not in add_body
assert "time(NULL) + timeout" not in renew_body
for makefile in (linux_makefile, nft_makefile):
    assert "miniupnpd_event_timeout_policy.h" in makefile
for token in (
    "test_timeout_parse",
    "Second-2147483648",
    "sEcOnD-InFiNiTe",
    "test_timeout_deadline",
    "test_event_clock_failure_sentinel_is_rejected",
    "maximum - (time_t)1",
    "MINIUPNPD_EVENT_MAX_SUBSCRIBERS + 1U",
):
    assert token in test

paths = (
    ".github/workflows/miniupnpd-event-subscriber-stability.yml",
    "trunk/user/miniupnpd/miniupnpd-2.x/upnpevents.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/upnpevents.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/upnphttp.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_event_subscription_policy.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/miniupnpd_event_timeout_policy.h",
    "trunk/user/miniupnpd/miniupnpd-2.x/tests/miniupnpd_event_subscription_policy_test.c",
    "trunk/user/miniupnpd/miniupnpd-2.x/Makefile.linux",
    "trunk/user/miniupnpd/miniupnpd-2.x/Makefile.linux_nft",
    "scripts/check_miniupnpd_event_subscription.py",
)
push, pr = workflow.split("  pull_request:", 1)[0], workflow.split("  pull_request:", 1)[1].split("permissions:", 1)[0]
for path in paths:
    quoted_path = '"' + path + '"'
    assert push.count(quoted_path) == 1, ("push path missing/duplicated", path)
    assert pr.count(quoted_path) == 1, ("pull_request path missing/duplicated", path)

print("MiniUPnP event subscription resource-cap source contract: PASS")
