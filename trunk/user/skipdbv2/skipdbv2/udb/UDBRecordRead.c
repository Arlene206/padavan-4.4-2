/* Bounded UDB record-header validation and payload reads. */
#include "UDB.h"
#include "UDBRecordInternal.h"
#include "../jfile/JFileInternal.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

/* Shared extent check for a fixed header plus its declared payload. */
static int UDBRecord_payloadFitsFile_(UDBRecord *self, size_t file_size, PID_TYPE payload_size)
{
    if (NULL == self || self->pos < (PID_TYPE)sizeof(PID_TYPE) ||
        self->pos > (PID_TYPE)LONG_MAX || self->pos > file_size)
        return 0;
    if (file_size - self->pos < sizeof(UDBRecordHeader))
        return 0;
    return payload_size <= file_size - self->pos - sizeof(UDBRecordHeader);
}

/* Clear retained bytes whenever a readable record no longer has valid payload data. */
static void UDBRecord_clearPayload_(UDBRecord *self)
{
    if (self != NULL && self->data != NULL)
        UArray_setSize_(self->data, 0);
}

int UDBRecord_readHeaderAtKnownPosition_(UDBRecord *self)
{
    int objectsRead;
    size_t file_size;

    if (NULL == self || NULL == self->file)
        return 0;
    if (!JFile_validateStreamPair_(self->file) ||
        NULL == self->file->file || self->file->maxPos < 0) {
        UDBRecord_clearPayload_(self);
        self->header.tag = RECORD_TAG_EMPTY;
        self->header.pid = 0;
        self->header.size = 0;
        return 0;
    }

    file_size = (size_t)self->file->maxPos;
    if (!UDBRecord_payloadFitsFile_(self, file_size, 0)) {
        UDBRecord_clearPayload_(self);
        self->header.tag = RECORD_TAG_EMPTY;
        self->header.pid = 0;
        self->header.size = 0;
        return 0;
    }

    JFile_setPosition_(self->file, (long)self->pos);
    objectsRead = JFile_fread(self->file,
                              (unsigned char *)&self->header,
                              sizeof(UDBRecordHeader), 1);

    if (objectsRead != 1 ||
        (self->header.tag != RECORD_TAG_NORMAL &&
         self->header.tag != RECORD_TAG_EMPTY) ||
        self->header.pid == 0 ||
        !UDBRecord_payloadFitsFile_(self, file_size, self->header.size)) {
        UDBRecord_clearPayload_(self);
        self->header.tag = RECORD_TAG_EMPTY;
        self->header.pid = 0;
        self->header.size = 0;
        return 0;
    }

    if (self->header.tag == RECORD_TAG_EMPTY)
        UDBRecord_clearPayload_(self);
    return 1;
}

int UDBRecord_readHeader(UDBRecord *self)
{
    UDBRecordHeader persisted_header;

    if (NULL == self || NULL == self->file)
        return 0;
    /*
     * A closed stream is unavailable, not evidence that the cached record
     * header is corrupt. Leave caller-owned metadata untouched until a read
     * can actually be performed.
     */
    if (!JFile_validateStreamPair_(self->file) ||
        NULL == self->file->file || self->file->maxPos < 0)
        return 0;

    if (!UDBRecord_headerAtBoundary_(self->file, self->pos,
                                     &persisted_header)) {
        UDBRecord_clearPayload_(self);
        self->header.tag = RECORD_TAG_EMPTY;
        self->header.pid = 0;
        self->header.size = 0;
        return 0;
    }

    self->header = persisted_header;
    if (self->header.tag == RECORD_TAG_EMPTY)
        UDBRecord_clearPayload_(self);
    return 1;
}

Datum UDBRecord_readDatumAtKnownPosition_(UDBRecord *self)
{
    UArray *ba;
    Datum d;
    PID_TYPE size;
    UDBRecordHeader old_header;
    long old_pos, old_max;

    d.size = 0;
    d.data = NULL;
    if (NULL == self || NULL == self->file)
        return d;
    if (!JFile_validateStreamPair_(self->file) ||
        NULL == self->file->file || self->file->maxPos < 0) {
        UDBRecord_clearPayload_(self);
        return d;
    }

    old_header = self->header;
    old_pos = self->file->pos;
    old_max = self->file->maxPos;
    if (!UDBRecord_readHeaderAtKnownPosition_(self))
        goto failed;
    if (self->header.tag != RECORD_TAG_NORMAL) {
        UDBRecord_clearPayload_(self);
        self->file->pos = old_pos;
        self->file->maxPos = old_max;
        return d;
    }

    /* Payload boundaries must come from the persisted, validated header. */
    size = self->header.size;
    if (!UDBRecord_payloadFitsFile_(self, (size_t)self->file->maxPos, size))
        goto failed;

    ba = UDBRecord_data(self);
    if (NULL == ba)
        goto failed;
    if (UArray_size(ba) != size)
        UArray_setSize_(ba, (size_t)size);
    if (UArray_size(ba) != size ||
        (size > 0 && NULL == UArray_bytes(ba)) ||
        self->pos > (PID_TYPE)LONG_MAX - sizeof(UDBRecordHeader)) {
        UArray_setSize_(ba, 0);
        goto failed;
    }

    errno = 0;
    JFile_fseek(self->file, (long)(self->pos + sizeof(UDBRecordHeader)), SEEK_SET);
    if (self->file->pos != (long)(self->pos + sizeof(UDBRecordHeader)) ||
        (size > 0 && JFile_fread(self->file,
            (unsigned char *)UArray_bytes(ba), (size_t)size, 1) != 1)) {
        UArray_setSize_(ba, 0);
        /*
         * A short payload read contradicts the cached committed extent. Close
         * the whole pair even if JFile_fread already closed one or both FILEs.
         */
        JFile_closeAfterPersistenceFailure_(self->file, errno);
        goto failed;
    }

    d.size = size;
    d.data = (unsigned char *)UArray_bytes(ba);
    self->file->pos = old_pos;
    self->file->maxPos = old_max;
    return d;

failed:
    UDBRecord_clearPayload_(self);
    self->header = old_header;
    self->file->pos = old_pos;
    self->file->maxPos = old_max;
    return d;
}

/*
 * Public record values may carry arbitrary caller-supplied positions. Validate
 * their physical origin before returning payload bytes; UDB_at_ uses the
 * private trusted path to retain constant-time PID-index lookup.
 */
Datum UDBRecord_readDatum(UDBRecord *self)
{
    Datum d;
    UDBRecordHeader persisted_header;

    d.size = 0;
    d.data = NULL;
    if (NULL == self || NULL == self->file)
        return d;
    /*
     * An unavailable stream cannot establish whether the record is corrupt.
     * Discard stale payload bytes, but preserve the last known header just as
     * UDBRecord_readHeader() and the trusted payload reader do.
     */
    if (!JFile_validateStreamPair_(self->file) ||
        NULL == self->file->file || self->file->maxPos < 0) {
        UDBRecord_clearPayload_(self);
        return d;
    }
    if (!UDBRecord_headerAtBoundary_(self->file, self->pos, &persisted_header)) {
        UDBRecord_clearPayload_(self);
        self->header.tag = RECORD_TAG_EMPTY;
        self->header.pid = 0;
        self->header.size = 0;
        return d;
    }

    self->header = persisted_header;
    if (persisted_header.tag != RECORD_TAG_NORMAL) {
        UDBRecord_clearPayload_(self);
        return d;
    }

    return UDBRecord_readDatumAtKnownPosition_(self);
}
