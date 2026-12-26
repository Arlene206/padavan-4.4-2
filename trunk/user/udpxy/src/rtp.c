/* @(#) implementation of RTP-protocol parsing functions for udpxy
 *
 * Copyright 2008-2011 Pavel V. Cherenkov (pcherenkov@gmail.com)
 *
 *  This file is part of udpxy.
 *
 *  udpxy is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  udpxy is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with udpxy.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <stdio.h>
#include <assert.h>
#include <sys/types.h>
#include <errno.h>

#include "rtp.h"
#include "mtrace.h"
#include "util.h"


/* check if the buffer is an RTP packet
 */
int
RTP_check( const char* buf, const size_t len, int* is_rtp, FILE* log )
{
    int rtp_version = 0;
    int rtp_payload_type = 0;

    assert( buf && len && is_rtp && log );

    if( len < RTP_MIN_SIZE ) {
        (void)tmfprintf( log, "RTP_check: buffer size [%lu] is "
                    "less than minimum [%lu]\n" , (u_long)len, (u_long)RTP_MIN_SIZE );
        return -1;
    }

    /* initial assumption: is NOT RTP */
    *is_rtp = 0;

    if( MPEG_TS_SIG == buf[0] ) {
        TRACE( (void)tmfputs( "MPEG-TS stream detected\n", log ) );
        return 0;
    }

    rtp_version = ( buf[0] & 0xC0 ) >> 6;
    if( RTP_VER2 != rtp_version ) {
        TRACE( (void)tmfprintf( log, "RTP_check: wrong RTP version [%d], "
                    "must be [%d]\n", (int)rtp_version, (int)RTP_VER2) );
        return 0;
    }

    if( len < RTP_HDR_SIZE ) {
        TRACE( (void)tmfprintf( log, "RTP_check: header size "
                    "is too small [%lu]\n", (u_long)len ) );
        return 0;
    }

    *is_rtp = 1;

    rtp_payload_type = buf[1] & 0x7F;
    switch( rtp_payload_type ) {
        case P_MPGA:
            TRACE( (void)tmfprintf( log, "RTP_check: [%d] MPEG audio stream\n",
                        (int)rtp_payload_type ) );
            break;
        case P_MPGV:
            TRACE( (void)tmfprintf( log, "RTP_check: [%d] MPEG video stream\n",
                        (int)rtp_payload_type ) );
            break;
        case P_MPGTS:
            TRACE( (void)tmfprintf( log, "RTP_check: [%d] MPEG TS stream\n",
                        (int)rtp_payload_type ) );
            break;

        default:
            (void) tmfprintf( log, "RTP_check: unsupported RTP "
                    "payload type [%d]\n", (int)rtp_payload_type );
            return -1;
    }

    return 0;
}


/* return 1 if buffer contains an RTP packet, 0 otherwise
 */
int
RTP_verify( const char* buf, const size_t len, FILE* log )
{
    int rtp_version = 0;
    int rtp_payload_type = 0;

    if( (len < RTP_MIN_SIZE) || (len < RTP_HDR_SIZE) ) {
        (void)tmfprintf( log, "RTP_verify: inappropriate size=[%lu] "
                "of RTP packet\n", (u_long)len );
        return 0;
    }

    rtp_version = ( buf[0] & 0xC0 ) >> 6;
    rtp_payload_type = buf[1] & 0x7F;

    /*
    TRACE( (void)tmfprintf( log, "RTP version [%d] at [%p]\n", rtp_version,
                (const void*)buf ) );
    */

    if( RTP_VER2 != rtp_version ) {
        /*
        TRACE( (void)tmfprintf( log, "RTP_verify: wrong RTP version [%d], "
                    "must be [%d]\n", (int)rtp_version, (int)RTP_VER2) );
        */
        return 0;
    }

    switch( rtp_payload_type ) {
        case P_MPGA:
        case P_MPGV:
        case P_MPGTS:
            break;
        default:
            (void) tmfprintf( log, "RTP_verify: unsupported RTP "
                    "payload type [%d]\n", (int)rtp_payload_type );
            return 0;
    }

    return 1;
}


/* calculate length of an RTP header
 *
 * On ENOMEM, hdrlen receives the minimum total byte count required to
 * continue parsing. RTP extension fields are located after the complete
 * CSRC list, and the 16-bit word count is decoded as an unsigned value.
 */
int
RTP_hdrlen( const char* buf, const size_t len, size_t* hdrlen, FILE* log )
{
    unsigned int rtp_payload, csrc_count;
    unsigned char first_byte, second_byte;
    size_t header_len, extension_header_len;
    size_t extension_words, extension_len;

    if (!hdrlen)
        return EINVAL;
    *hdrlen = 0U;
    if (!buf)
        return EINVAL;

    if (len < RTP_HDR_SIZE) {
        *hdrlen = RTP_HDR_SIZE;
        return ENOMEM;
    }

    first_byte = (unsigned char)buf[0];
    second_byte = (unsigned char)buf[1];
    rtp_payload = (unsigned int)(second_byte & 0x7FU);
    csrc_count = (unsigned int)(first_byte & 0x0FU);

    if (rtp_payload != P_MPGA && rtp_payload != P_MPGV &&
        rtp_payload != P_MPGTS) {
        if (log)
            (void)tmfprintf(log, "RTP_process: Unsupported payload type [%u]\n",
                            rtp_payload);
        return -1;
    }

    header_len = RTP_HDR_SIZE + ((size_t)csrc_count * CSRC_SIZE);
    if (len < header_len) {
        *hdrlen = header_len;
        return ENOMEM;
    }

    if ((first_byte & 0x10U) != 0U) {
        extension_header_len = header_len + XTSIZE;
        if (len < extension_header_len) {
            *hdrlen = extension_header_len;
            return ENOMEM;
        }

        extension_words =
            ((size_t)(unsigned char)buf[header_len + 2U] << 8) |
            (size_t)(unsigned char)buf[header_len + 3U];
        extension_len = XTSIZE + (extension_words * 4U);
        header_len += extension_len;
        if (len < header_len) {
            *hdrlen = header_len;
            return ENOMEM;
        }
    }

    /* Keep the MPEG profile-specific four-byte prefix supported by udpxy. */
    if (rtp_payload == P_MPGA || rtp_payload == P_MPGV) {
        header_len += 4U;
        if (len < header_len) {
            *hdrlen = header_len;
            return ENOMEM;
        }
    }

    *hdrlen = header_len;
    return 0;
}


/* process RTP package to retrieve the payload
 */
int
RTP_process( void** pbuf, size_t* len, int verify, FILE* log )
{
    char* buf;
    size_t pkt_len, front_skip = 0U, pad_len = 0U;

    if (!pbuf || !len || !*pbuf || !log) {
        errno = EINVAL;
        return -1;
    }

    buf = (char*)*pbuf;
    pkt_len = *len;

    if (verify && !RTP_verify(buf, pkt_len, log))
        return -1;

    /* Structural bounds apply even when file conversion disables payload
     * verification. Do not allow a malformed packet to wrap the length. */
    if (RTP_hdrlen(buf, pkt_len, &front_skip, log) != 0)
        return -1;
    if (front_skip > pkt_len) {
        errno = EINVAL;
        return -1;
    }

    if (((unsigned char)buf[0] & 0x20U) != 0U) {
        if (pkt_len == front_skip) {
            errno = EINVAL;
            return -1;
        }
        pad_len = (size_t)(unsigned char)buf[pkt_len - 1U];
        if (pad_len == 0U || pad_len > pkt_len - front_skip) {
            (void)tmfprintf(log,
                            "RTP_process: invalid padding length [%lu] for packet [%lu]\n",
                            (u_long)pad_len, (u_long)pkt_len);
            errno = EINVAL;
            return -1;
        }
    }

    *pbuf = buf + front_skip;
    *len = pkt_len - front_skip - pad_len;
    return 0;
}


/* __EOF__ */

