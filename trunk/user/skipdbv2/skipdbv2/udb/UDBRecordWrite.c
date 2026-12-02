/* UDB record-header persistence, append, and removal operations. */
#include "UDB.h"
#include "../jfile/JFileInternal.h"
#include "UDBRecordInternal.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <sys/types.h>
#include <unistd.h>

/* Restore JFile's logical cursor bounds after a failed record mutation. */
static void UDBRecord_restoreFileState_(JFile *file, long position, long max_position)
{
    if (NULL == file)
        return;
    file->pos = position;
    file->maxPos = max_position;
}

int UDBRecord_remove(UDBRecord *self)
{
    UDBRecordHeader caller_header, stored_header;
    long old_pos, old_max;

    if (NULL == self || NULL == self->file)
        return 0;
    if (!JFile_validateStreamPair_(self->file))
        return 0;
    if (NULL == self->file->file || self->file->maxPos < 0 ||
        self->pos > (PID_TYPE)LONG_MAX ||
        self->pos < (PID_TYPE)sizeof(PID_TYPE) ||
        self->pos > (PID_TYPE)self->file->maxPos ||
        (PID_TYPE)self->file->maxPos - self->pos < sizeof(UDBRecordHeader))
        return 0;

    /* The public record struct may contain a stale header cache. */
    caller_header = self->header;
    old_pos = self->file->pos;
    old_max = self->file->maxPos;
    /*
     * A header-shaped byte sequence in another record's payload is not a
     * physical row. Validate the entire persisted extent chain before
     * changing the record tag, even when the caller supplied a public UDBRecord.
     */
    if (!UDBRecord_headerAtBoundary_(self->file, self->pos, &stored_header)) {
        self->header = caller_header;
        UDBRecord_restoreFileState_(self->file, old_pos, old_max);
        return 0;
    }

    /* Preserve the persisted PID and payload extent; only change the tag. */
    self->header = stored_header;
    self->header.tag = RECORD_TAG_EMPTY;
    if (!UDBRecord_saveHeaderAtKnownPosition_(self)) {
        self->header = stored_header;
        UDBRecord_restoreFileState_(self->file, old_pos, old_max);
        return 0;
    }
    return 1;
}

// save ----------------------------------------- 

/*
 * Internal writer for operations that have already validated or constructed
 * the physical extent (append, remove, and compaction).
 */
int UDBRecord_saveHeaderAtKnownPosition_(UDBRecord *self)
{
    long old_pos, old_max;

    /* Offset zero is reserved for the persisted first-empty pointer. */
    if (NULL == self || NULL == self->file)
        return 0;
    if (!JFile_validateStreamPair_(self->file))
        return 0;
    if (NULL == self->file->file || self->file->maxPos < 0 ||
        self->pos < (PID_TYPE)sizeof(PID_TYPE) ||
        self->pos > (PID_TYPE)LONG_MAX ||
        self->pos > (PID_TYPE)self->file->maxPos ||
        self->pos > (PID_TYPE)LONG_MAX - (PID_TYPE)sizeof(UDBRecordHeader) ||
        self->header.pid == 0 ||
        (self->header.tag != RECORD_TAG_NORMAL &&
         self->header.tag != RECORD_TAG_EMPTY) ||
        self->header.size > (PID_TYPE)LONG_MAX -
            (PID_TYPE)sizeof(UDBRecordHeader) ||
        self->pos > (PID_TYPE)LONG_MAX -
            (PID_TYPE)sizeof(UDBRecordHeader) - self->header.size ||
        (self->pos < (PID_TYPE)self->file->maxPos &&
         (PID_TYPE)self->file->maxPos - self->pos < sizeof(UDBRecordHeader)))
        return 0;

    old_pos = self->file->pos;
    old_max = self->file->maxPos;
    JFile_setPosition_(self->file, (long)self->pos);
    if (JFile_fwrite(self->file, (unsigned char *)&self->header,
                     sizeof(UDBRecordHeader), 1) == 1) {
        /* Tombstones have no readable payload, including after compaction. */
        if (self->header.tag == RECORD_TAG_EMPTY && self->data != NULL)
            UArray_setSize_(self->data, 0);
        return 1;
    }
    UDBRecord_restoreFileState_(self->file, old_pos, old_max);
    return 0;
}

/* Public saves may only update a persisted row at a real boundary, keeping
 * its PID and extent fixed, or append a new header at EOF. */
int UDBRecord_saveHeader(UDBRecord *self)
{
    UDBRecordHeader persisted_header, caller_header;
    int has_persisted_header = 0;

    if (NULL == self || NULL == self->file)
        return 0;
    if (!JFile_validateStreamPair_(self->file))
        return 0;
    if (NULL == self->file->file || self->file->maxPos < 0 ||
        self->pos < (PID_TYPE)sizeof(PID_TYPE) ||
        self->pos > (PID_TYPE)LONG_MAX ||
        self->pos > (PID_TYPE)self->file->maxPos ||
        self->header.pid == 0 ||
        (self->header.tag != RECORD_TAG_NORMAL &&
         self->header.tag != RECORD_TAG_EMPTY))
        return 0;

    caller_header = self->header;
    if (self->pos < (PID_TYPE)self->file->maxPos) {
        if (!UDBRecord_headerAtBoundary_(self->file, self->pos,
                                         &persisted_header) ||
            persisted_header.pid != self->header.pid ||
            persisted_header.size != self->header.size ||
            (persisted_header.tag != self->header.tag &&
             !(persisted_header.tag == RECORD_TAG_NORMAL &&
               self->header.tag == RECORD_TAG_EMPTY)))
            return 0;
        has_persisted_header = 1;
    }

    if (!UDBRecord_saveHeaderAtKnownPosition_(self)) {
        /* Restore persisted state for an existing row; preserve an EOF append's input. */
        self->header = has_persisted_header ? persisted_header : caller_header;
        return 0;
    }
    return 1;
}

static int UDBRecord_rollbackSave(UDBRecord *self, long log_start,
                                  long old_file_pos, long old_max_pos)
{
    JFile *file = self->file;

    if (file->journalingOn) {
        if (file->log && log_start >= 0 &&
            fflush(file->log) == 0 &&
            ftruncate(fileno(file->log), (off_t)log_start) == 0 &&
            fseek(file->log, log_start, SEEK_SET) == 0) {
            clearerr(file->log);
            UDBRecord_restoreFileState_(file, old_file_pos, old_max_pos);
            return 1;
        }
    } else if (file->file && old_file_pos == old_max_pos &&
               ftruncate(fileno(file->file), (off_t)old_max_pos) == 0 &&
               fseek(file->file, old_file_pos, SEEK_SET) == 0) {
        clearerr(file->file);
        UDBRecord_restoreFileState_(file, old_file_pos, old_max_pos);
        return 1;
    }

    /* A failed rollback makes the whole data/journal pair unsafe to reuse. */
    JFile_closeAfterPersistenceFailure_(file, errno);
    return 0;
}

int UDBRecord_saveWithDatum_(UDBRecord *self, Datum d)
{
    UDBRecordHeader old_header;
    long old_file_pos, old_max_pos, log_start = -1;

    if (NULL == self || NULL == self->file ||
        !JFile_validateStreamPair_(self->file) ||
        (d.size > 0 && NULL == d.data) ||
        self->file->file == NULL || self->file->maxPos < 0 ||
        d.size > (size_t)LONG_MAX - sizeof(UDBRecordHeader) ||
        self->pos > (PID_TYPE)LONG_MAX - sizeof(UDBRecordHeader) - d.size)
        return 0;

    old_file_pos = self->file->pos;
    old_max_pos = self->file->maxPos;
    /* This API creates a row; replacement is implemented by append + retire. */
    if (self->pos != (PID_TYPE)old_max_pos)
        return 0;
    if (self->file->journalingOn) {
        if (NULL == self->file->log ||
            fseek(self->file->log, 0, SEEK_END) != 0 ||
            (log_start = ftell(self->file->log)) < 0)
            return 0;
    } else if (self->pos != (PID_TYPE)old_max_pos) {
        return 0;
    }

    old_header = self->header;
    self->header.tag = RECORD_TAG_NORMAL;
    self->header.size = d.size;
    if (!UDBRecord_saveHeaderAtKnownPosition_(self))
        goto failed;
    if (d.size > 0 &&
        JFile_fwrite(self->file, d.data, d.size, 1) != 1)
        goto failed;
    /* The cursor may be reused from another row; do not expose its old cache. */
    if (self->data != NULL)
        UArray_setSize_(self->data, 0);
    return 1;

failed:
    UDBRecord_rollbackSave(self, log_start, old_file_pos, old_max_pos);
    /*
     * This cursor has been moved to the append EOF; its previous row cache
     * no longer describes the failed append position.
     */
    if (self->data != NULL)
        UArray_setSize_(self->data, 0);
    self->header = old_header;
    return 0;
}
