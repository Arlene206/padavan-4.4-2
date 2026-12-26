/* Persisted first-empty offset and recoverable free-list metadata. */
#include "UDB.h"
#include "UDBRecordInternal.h"
#include "UDBRecordsInternal.h"
#include "../jfile/JFileInternal.h"
#include <stdio.h>
#include <limits.h>

/* Close an incomplete persistence pair before exposing free-list state. */
static int UDBRecords_hasDataStream_(JFile *file)
{
    if (NULL == file || !JFile_validateStreamPair_(file))
        return 0;
    return file->file != NULL;
}

// first empty record ------------------------------------ 

/* Validate nonzero free-list pointers as complete physical record headers. */
static int UDBRecords_isValidEmptyPosition_(PID_TYPE pos, size_t file_size)
{
	return pos >= sizeof(PID_TYPE) && (size_t)pos <= file_size &&
		file_size - (size_t)pos >= sizeof(UDBRecordHeader);
}

UDBRecord *UDBRecords_findFirstEmptyRecord(UDBRecords *self)
{
	UDBRecord *record;
	if (NULL == self)
		return NULL;
	record = UDBRecords_firstRecord(self);
	
	while (record)
	{	
		if (UDBRecord_isEmpty(record)) return record;
		record = UDBRecords_nextRecord(self);
	}
	
	return NULL;
}

/*
 UDBRecord *UDBRecords_nextEmptyRecordAfter_(UDBRecords *self, UDBRecord *record)
 {
	 UDBRecord *record;
	 
	 while (record = UDBRecords_nextRecord(self))
	 {	
		 if (UDBRecord_isEmpty(record)) return record;
	 }
	 
	 return NULL;
 }
 */

PID_TYPE UDBRecords_firstEmptyRecordPos(UDBRecords *self)
{
	PID_TYPE pos = 0;
	size_t file_size;
	long old_file_pos, old_max_pos;

	if (NULL == self || !UDBRecords_hasDataStream_(self->file) ||
		self->file->maxPos < 0)
		return 0;
	file_size = (size_t)self->file->maxPos;
	if (file_size < sizeof(PID_TYPE)) {
		self->firstEmptyPos = 0;
		return 0;
	}

	old_file_pos = self->file->pos;
	old_max_pos = self->file->maxPos;
	JFile_setPosition_(self->file, 0);
	if (JFile_fread(self->file, (unsigned char *)&pos, sizeof(PID_TYPE), 1) != 1) {
		/* The metadata block must exist once finishOpening accepted the file.
		 * Never downgrade a failed read to the valid 'no free record' value. */
		fprintf(stderr, "UDBRecords: failed reading first-empty metadata\n");
		JFile_close(self->file);
		self->firstEmptyPos = 0;
		return 0;
	}
	if (pos != 0) {
		UDBRecordHeader candidate_header;

		/*
		 * The offset-zero value is only a hint. Verify that it names a real
		 * empty extent in the physical chain; payload bytes may mimic headers.
		 */
		if (!UDBRecords_isValidEmptyPosition_(pos, file_size) ||
			!UDBRecord_headerAtBoundary_(self->file, pos, &candidate_header) ||
			candidate_header.tag != RECORD_TAG_EMPTY)
			pos = 0;
	}

	self->firstEmptyPos = pos;
	/* A metadata query must not disturb a caller's physical record cursor. */
	self->file->pos = old_file_pos;
	self->file->maxPos = old_max_pos;
	return pos;
}

int UDBRecords_firstEmptyRecordPosAtKnownPosition_(UDBRecords *self, PID_TYPE pos)
{
	PID_TYPE old_empty;
	long old_file_pos, old_max_pos;

	if (NULL == self || !UDBRecords_hasDataStream_(self->file) ||
		self->file->log == NULL || self->file->maxPos < 0 ||
		(self->file->maxPos > 0 &&
		 (size_t)self->file->maxPos < sizeof(PID_TYPE)) ||
		pos > (PID_TYPE)LONG_MAX)
		return 0;
	if (pos != 0 &&
		!UDBRecords_isValidEmptyPosition_(pos, (size_t)self->file->maxPos))
		return 0;

	old_empty = self->firstEmptyPos;
	old_file_pos = self->file->pos;
	old_max_pos = self->file->maxPos;
	self->firstEmptyPos = pos;
	JFile_setPosition_(self->file, 0);
	if (JFile_fwrite(self->file, (unsigned char *)&self->firstEmptyPos,
			 sizeof(PID_TYPE), 1) != 1) {
		self->firstEmptyPos = old_empty;
		self->file->pos = old_file_pos;
		self->file->maxPos = old_max_pos;
		return 0;
	}
	/* Writing offset-zero metadata must preserve the active record cursor. */
	self->file->pos = old_file_pos;
	self->file->maxPos = old_max_pos;
	return 1;
}

/*
 * Public callers may only publish a pointer to an existing physical record
 * boundary. Compaction uses the internal helper for newly constructed holes.
 */
int UDBRecords_firstEmptyRecordPos_(UDBRecords *self, PID_TYPE pos)
{
	UDBRecordHeader header;

	if (pos != 0 &&
		(NULL == self || NULL == self->file ||
		 !UDBRecord_headerAtBoundary_(self->file, pos, &header) ||
		 header.tag != RECORD_TAG_EMPTY))
		return 0;
	return UDBRecords_firstEmptyRecordPosAtKnownPosition_(self, pos);
}

/*
 * Compaction fast path for a firstEmptyPos checked at the start of its bounded
 * time slice, or written by a trusted operation during that same slice.
 */
UDBRecord *UDBRecords_firstEmptyRecordAtKnownPosition_(UDBRecords *self)
{
	if (NULL == self || !UDBRecords_hasDataStream_(self->file) ||
		NULL == self->record || NULL == self->firstEmptyRecord ||
		self->firstEmptyPos == 0)
		return NULL;

	UDBRecord_setJFile_(self->firstEmptyRecord, self->file);
	UDBRecord_setPos_(self->firstEmptyRecord, self->firstEmptyPos);
	if (UDBRecord_readHeaderAtKnownPosition_(self->firstEmptyRecord) &&
		UDBRecord_isEmpty(self->firstEmptyRecord))
		return self->firstEmptyRecord;

	return NULL;
}

/*
 * Public callers can mutate the exposed firstEmptyPos cache. Verify it against
 * the persisted physical chain before trusting a header-shaped byte sequence.
 */
UDBRecord *UDBRecords_firstEmptyRecord(UDBRecords *self)
{
	UDBRecord *found;
	UDBRecordHeader persisted_header;

	if (NULL == self || !UDBRecords_hasDataStream_(self->file) ||
		NULL == self->record || NULL == self->firstEmptyRecord)
		return NULL;

	if (self->firstEmptyPos) {
		if (UDBRecord_headerAtBoundary_(self->file, self->firstEmptyPos,
				&persisted_header) &&
			persisted_header.tag == RECORD_TAG_EMPTY) {
			UDBRecord_setJFile_(self->firstEmptyRecord, self->file);
			UDBRecord_setPos_(self->firstEmptyRecord, self->firstEmptyPos);
			self->firstEmptyRecord->header = persisted_header;
			return self->firstEmptyRecord;
		}
		self->firstEmptyPos = 0;
	}

	/* Recover stale metadata by scanning only validated physical records. */
	found = UDBRecords_findFirstEmptyRecord(self);
	if (found) {
		UDBRecord_setJFile_(self->firstEmptyRecord, self->file);
		UDBRecord_setPos_(self->firstEmptyRecord, UDBRecord_pos(found));
		self->firstEmptyRecord->header = found->header;
		self->firstEmptyPos = UDBRecord_pos(found);
		return self->firstEmptyRecord;
	}
	self->firstEmptyPos = 0;
	return NULL;
}
