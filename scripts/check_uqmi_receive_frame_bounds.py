#!/usr/bin/env python3
"""Guard the QMI stream receiver against inconsistent outer/TLV lengths."""
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


def function_body(source: str, signature: str) -> str:
    start = source.index(signature)
    brace = source.index("{", start)
    depth = 0
    for position in range(brace, len(source)):
        if source[position] == "{":
            depth += 1
        elif source[position] == "}":
            depth -= 1
            if depth == 0:
                return source[brace + 1:position]
    raise AssertionError("unterminated function: " + signature)


dev = (ROOT / "trunk/user/uqmi/dev.c").read_text()
policy = (ROOT / "trunk/user/uqmi/uqmi-qmi-frame-policy.h").read_text()
test = (ROOT / "trunk/user/uqmi/tests/qmi_frame_bounds.c").read_text()
receive = function_body(dev, "static void qmi_notify_read(")
compact = "".join(receive.split())

length_guard = "if(len<(int)(offsetof(structqmi_msg,qmux.len)+sizeof(msg->qmux.len)))return;"
assert length_guard in compact
assert compact.index(length_guard) < compact.index("msg_len=le16_to_cpu(msg->qmux.len)+1;")
assert compact.index("if(len<msg_len)return;") < compact.index("uqmi_qmi_frame_payload_is_bounded")
assert "msg->qmux.service==QMI_SERVICE_CTL" in compact
assert "offsetof(structqmi_msg,ctl.tlv)" in compact
assert "offsetof(structqmi_msg,svc.tlv)" in compact
assert "le16_to_cpu(msg->ctl.tlv_len)" in compact
assert "le16_to_cpu(msg->svc.tlv_len)" in compact
assert "uqmi_qmi_frame_payload_is_bounded" in compact
assert compact.index("uqmi_qmi_frame_payload_is_bounded") < compact.index("qmi_process_msg(qmi,msg)")
assert "ustream_consume(us,msg_len);continue;" in compact
assert "marker==UQMI_QMUX_MARKER" in "".join(policy.split())
assert "tlv_offset<=frame_length" in "".join(policy.split())
assert "tlv_length==frame_length-tlv_offset" in "".join(policy.split())
for marker in (
    "test_valid_control_and_service_frames",
    "test_malformed_outer_and_inner_lengths_are_rejected",
):
    assert marker in test and marker + "();" in test

print("uqmi inbound QMUX/TLV frame-boundary source contract: PASS")
