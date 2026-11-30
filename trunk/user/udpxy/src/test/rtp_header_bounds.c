/* GNU89 regression tests for RTP variable-header and padding bounds. */
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "rtp.h"
#include "util.h"

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "%s:%d: check failed: %s", __FILE__, __LINE__, #condition); \
        return __LINE__; \
    } \
} while (0)

int
tmfprintf(FILE *stream, const char *format, ...)
{
    (void)stream;
    (void)format;
    return 0;
}

int
tmfputs(const char *text, FILE *stream)
{
    (void)text;
    (void)stream;
    return 0;
}

static int
test_fixed_and_csrc_headers(FILE *log)
{
    char packet[32];
    size_t header_len = 0U;

    memset(packet, 0, sizeof(packet));
    packet[0] = (char)0x80;
    packet[1] = P_MPGTS;
    CHECK(RTP_hdrlen(packet, 11U, &header_len, log) == ENOMEM);
    CHECK(header_len == RTP_HDR_SIZE);
    CHECK(RTP_hdrlen(packet, RTP_HDR_SIZE, &header_len, log) == 0);
    CHECK(header_len == RTP_HDR_SIZE);

    packet[0] = (char)0x81;
    CHECK(RTP_hdrlen(packet, RTP_HDR_SIZE, &header_len, log) == ENOMEM);
    CHECK(header_len == RTP_HDR_SIZE + CSRC_SIZE);
    CHECK(RTP_hdrlen(packet, RTP_HDR_SIZE + CSRC_SIZE, &header_len, log) == 0);
    CHECK(header_len == RTP_HDR_SIZE + CSRC_SIZE);
    return 0;
}

static int
test_extension_follows_complete_csrc_list(FILE *log)
{
    char packet[32];
    size_t header_len = 0U;

    memset(packet, 0, sizeof(packet));
    packet[0] = (char)0x90;
    packet[1] = P_MPGTS;
    packet[14] = (char)0xBE;
    packet[15] = (char)0xDE;
    packet[17] = 1;
    CHECK(RTP_hdrlen(packet, 15U, &header_len, log) == ENOMEM);
    CHECK(header_len == 16U);
    CHECK(RTP_hdrlen(packet, 16U, &header_len, log) == ENOMEM);
    CHECK(header_len == 20U);
    CHECK(RTP_hdrlen(packet, 19U, &header_len, log) == ENOMEM);
    CHECK(header_len == 20U);
    CHECK(RTP_hdrlen(packet, 20U, &header_len, log) == 0);
    CHECK(header_len == 20U);

    memset(packet, 0, sizeof(packet));
    packet[0] = (char)0x91;
    packet[1] = P_MPGTS;
    packet[12] = 0x22;
    packet[13] = 0x33;
    packet[14] = 0x44;
    packet[15] = 0x55;
    packet[16] = (char)0xBE;
    packet[17] = (char)0xDE;
    packet[19] = 1;
    CHECK(RTP_hdrlen(packet, 12U, &header_len, log) == ENOMEM);
    CHECK(header_len == 16U);
    CHECK(RTP_hdrlen(packet, 16U, &header_len, log) == ENOMEM);
    CHECK(header_len == 20U);
    CHECK(RTP_hdrlen(packet, 20U, &header_len, log) == ENOMEM);
    CHECK(header_len == 24U);
    CHECK(RTP_hdrlen(packet, 24U, &header_len, log) == 0);
    CHECK(header_len == 24U);
    return 0;
}

static int
test_extension_word_is_unsigned(FILE *log)
{
    char packet[24];
    size_t header_len = 0U;

    memset(packet, 0, sizeof(packet));
    packet[0] = (char)0x90;
    packet[1] = P_MPGTS;
    packet[14] = (char)0x80;
    packet[15] = 0;
    CHECK(RTP_hdrlen(packet, 16U, &header_len, log) == ENOMEM);
    CHECK(header_len == 131088U);

    memset(packet, 0, sizeof(packet));
    packet[0] = (char)0x91;
    packet[1] = P_MPGTS;
    packet[18] = (char)0x80;
    packet[19] = 0;
    CHECK(RTP_hdrlen(packet, 20U, &header_len, log) == ENOMEM);
    CHECK(header_len == 131092U);
    return 0;
}

static int
test_audio_profile_prefix_is_retained(FILE *log)
{
    char packet[16];
    size_t header_len = 0U;

    memset(packet, 0, sizeof(packet));
    packet[0] = (char)0x80;
    packet[1] = P_MPGA;
    CHECK(RTP_hdrlen(packet, sizeof(packet), &header_len, log) == 0);
    CHECK(header_len == RTP_HDR_SIZE + 4U);
    return 0;
}

static int
test_valid_padding_is_removed(FILE *log)
{
    char packet[16];
    void *payload;
    size_t payload_len = sizeof(packet);

    memset(packet, 0, sizeof(packet));
    packet[0] = (char)0xA0;
    packet[1] = P_MPGTS;
    packet[15] = 2;
    payload = packet;
    CHECK(RTP_process(&payload, &payload_len, 0, log) == 0);
    CHECK(payload == packet + RTP_HDR_SIZE);
    CHECK(payload_len == 2U);
    return 0;
}

static int
check_invalid_padding(unsigned char pad_count, FILE *log)
{
    char packet[16];
    void *payload;
    size_t payload_len = sizeof(packet);

    memset(packet, 0, sizeof(packet));
    packet[0] = (char)0xA0;
    packet[1] = P_MPGTS;
    packet[15] = (char)pad_count;
    payload = packet;
    CHECK(RTP_process(&payload, &payload_len, 0, log) == -1);
    CHECK(payload == packet);
    CHECK(payload_len == sizeof(packet));
    return 0;
}

static int
test_padding_is_validated_without_payload_verification(FILE *log)
{
    char packet[16];
    void *payload;
    size_t payload_len;

    CHECK(check_invalid_padding(0U, log) == 0);
    CHECK(check_invalid_padding(5U, log) == 0);
    CHECK(check_invalid_padding(0x80U, log) == 0);

    memset(packet, 0, sizeof(packet));
    packet[0] = (char)0x90;
    packet[1] = P_MPGTS;
    packet[15] = 1;
    payload = packet;
    payload_len = sizeof(packet);
    CHECK(RTP_process(&payload, &payload_len, 0, log) == -1);
    CHECK(payload == packet);
    CHECK(payload_len == sizeof(packet));

    memset(packet, 0, sizeof(packet));
    packet[0] = (char)0x81;
    packet[1] = P_MPGTS;
    payload = packet;
    payload_len = RTP_HDR_SIZE;
    CHECK(RTP_process(&payload, &payload_len, 0, log) == -1);
    CHECK(payload == packet);
    CHECK(payload_len == RTP_HDR_SIZE);
    return 0;
}

int
main(void)
{
    FILE *log = tmpfile();
    int rc = 0;

    if (!log) {
        perror("tmpfile");
        return 1;
    }

    rc = test_fixed_and_csrc_headers(log);
    if (rc == 0) rc = test_extension_follows_complete_csrc_list(log);
    if (rc == 0) rc = test_extension_word_is_unsigned(log);
    if (rc == 0) rc = test_audio_profile_prefix_is_retained(log);
    if (rc == 0) rc = test_valid_padding_is_removed(log);
    if (rc == 0) rc = test_padding_is_validated_without_payload_verification(log);

    fclose(log);
    if (rc != 0)
        return rc;
    puts("UDPXY RTP variable-header and padding bounds regression: PASS");
    return 0;
}
