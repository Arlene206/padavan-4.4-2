/* Validated physical record cursor and mutation operations. */
#include "UDB.h"
#include "UDBRecordInternal.h"
#include "UDBRecordsInternal.h"
#include <stdio.h>
#include "../jfile/JFileInternal.h"
#include <limits.h>



/* Every cursor operation must reject and close a half-open journal pair. */
static int UDBRecords_hasDataStream_(JFile *file)
{
	return file != NULL && JFile_validateStreamPair_(file) &&
		file->file != NULL;
}

// ops -------------------------------------------------- 

UDBRecord *UDBRecords_firstRecord(UDBRecords *self)
{
	if (NULL == self || NULL == self->file ||
		!UDBRecords_hasDataStream_(self->file) || NULL == self->record ||
		self->file->maxPos < (long)sizeof(PID_TYPE))
		return NULL;
	/* The data file begins with firstEmptyPos at offset zero. */
	return UDBRecords_recordAtKnownPosition_(self, sizeof(PID_TYPE));
}

UDBRecord *UDBRecords_newRecord(UDBRecords *self)
{
	if (NULL == self || NULL == self->record || NULL == self->file ||
		!UDBRecords_hasDataStream_(self->file) || self->file->maxPos < 0)
		return NULL;
	UDBRecord_setPosToEnd(self->record);
	return self->record;
}

/* Compute a representable next-record offset for either cursor operation. */
static int UDBRecords_nextPosition_(UDBRecord *record, PID_TYPE *next_pos)
{
	PID_TYPE size;
	UDBRecordHeader previous_header;
	JFile *file;
	long previous_pos, previous_max;

	if (NULL == record || NULL == next_pos || NULL == record->file ||
		!UDBRecords_hasDataStream_(record->file) ||
		record->pos < (PID_TYPE)sizeof(PID_TYPE))
		return 0;

	file = record->file;
	if (file->maxPos < 0)
		return 0;
	/*
	 * Exactly EOF is the normal end-of-records sentinel. It can occur after
	 * UDBRecords_newRecord() or after compaction truncates a trailing tombstone;
	 * neither case is a corrupt header or a reason to close the data/journal pair.
	 */
	if (record->pos == (PID_TYPE)file->maxPos) {
		record->header.tag = RECORD_TAG_EMPTY;
		record->header.pid = 0;
		record->header.size = 0;
		if (record->data != NULL)
			UArray_setSize_(record->data, 0);
		return 0;
	}
	previous_header = record->header;
	previous_pos = file->pos;
	previous_max = file->maxPos;
	if (!UDBRecord_readHeaderAtKnownPosition_(record)) {
		/* A broken chain must not be advanced using stale cached metadata. */
		record->header = previous_header;
		file->pos = previous_pos;
		file->maxPos = previous_max;
		JFile_close(file);
		return 0;
	}

	size = UDBRecord_totalSize(record);
	if (size == 0 || size > (PID_TYPE)LONG_MAX ||
		record->pos > (PID_TYPE)LONG_MAX - size) {
		record->header = previous_header;
		file->pos = previous_pos;
		file->maxPos = previous_max;
		JFile_close(file);
		return 0;
	}

	/* Preserve JFile's logical cursor while retaining the refreshed header. */
	*next_pos = record->pos + size;
	file->pos = previous_pos;
	file->maxPos = previous_max;
	return 1;
}

UDBRecord *UDBRecords_nextRecord(UDBRecords *self)
{
	PID_TYPE nextPos;
	if (NULL == self || NULL == self->record)
		return NULL;
	if (!UDBRecords_nextPosition_(self->record, &nextPos))
		return NULL;
	return UDBRecords_recordAtKnownPosition_(self, nextPos);
}

/*
 * Internal relative lookup for a record position already trusted by the
 * free-list cache or a validated cursor. Keep compaction from rescanning the
 * entire file for every hole/row pair.
 */
UDBRecord *UDBRecords_recordAfterKnownPosition_(UDBRecords *self,
                                                UDBRecord *record)
{
	PID_TYPE nextPos;

	if (NULL == self || NULL == record || NULL == self->record ||
		NULL == self->file || record->file != self->file)
		return NULL;
	if (!UDBRecords_nextPosition_(record, &nextPos))
		return NULL;
	return UDBRecords_recordAtKnownPosition_(self, nextPos);
}

/* Public callers may supply arbitrary record pointers, so verify the origin. */
UDBRecord *UDBRecords_recordAfter_(UDBRecords *self, UDBRecord *record)
{
	UDBRecordHeader persisted_header;
	UDBRecord persisted_record;

	if (NULL == self || NULL == record || NULL == self->record ||
		NULL == self->file || record->file != self->file)
		return NULL;
	if (!UDBRecord_headerAtBoundary_(self->file, record->pos,
			&persisted_header))
		return NULL;

	/*
	 * The caller owns the record cursor and may have modified its cached
	 * header. Advance using the on-disk header verified at this boundary,
	 * never using caller-controlled size metadata.
	 */
	persisted_record = *record;
	/* The private header probe must not mutate the caller's cached payload. */
	persisted_record.data = NULL;
	persisted_record.header = persisted_header;
	return UDBRecords_recordAfterKnownPosition_(self, &persisted_record);
}


/*
 * Fast path for offsets derived from a validated cursor or the PID index.
 * Arbitrary externally supplied offsets must use recordAtPos_() below.
 */
UDBRecord *UDBRecords_recordAtKnownPosition_(UDBRecords *self, PID_TYPE pos)
{
	long file_size;

	if (NULL == self || NULL == self->record || NULL == self->file ||
		!UDBRecords_hasDataStream_(self->file) ||
		pos < (PID_TYPE)sizeof(PID_TYPE) || pos > (PID_TYPE)LONG_MAX)
		return NULL;
	file_size = self->file->maxPos;
	if (file_size < 0 || pos > (PID_TYPE)file_size) {
		fprintf(stderr, "UDBRecords: record position is beyond end of file\n");
		JFile_close(self->file);
		return NULL;
	}
	/* Exactly EOF is a normal end-of-records sentinel. Any other failed
	 * header read means the record chain is truncated or corrupt. */
	if (pos == (PID_TYPE)file_size)
		return NULL;
	if ((PID_TYPE)file_size - pos < sizeof(UDBRecordHeader)) {
		fprintf(stderr, "UDBRecords: truncated record header\n");
		JFile_close(self->file);
		return NULL;
	}

	UDBRecord_setJFile_(self->record, self->file);
	UDBRecord_setPos_(self->record, pos);

	if (UDBRecord_readHeaderAtKnownPosition_(self->record))
		return self->record;

	fprintf(stderr, "UDBRecords: invalid record header at position %lu\n",
		(unsigned long)pos);
	JFile_close(self->file);
	return NULL;
}

/*
 * Public arbitrary-offset lookup must prove that the requested position is a
 * physical record boundary. Header-shaped bytes inside payload data are not
 * records, even when they form a syntactically valid UDBRecordHeader.
 */
UDBRecord *UDBRecords_recordAtPos_(UDBRecords *self, PID_TYPE pos)
{
	UDBRecordHeader persisted_header;
	long file_size;

	if (NULL == self || NULL == self->record || NULL == self->file ||
		!UDBRecords_hasDataStream_(self->file) ||
		pos < (PID_TYPE)sizeof(PID_TYPE) || pos > (PID_TYPE)LONG_MAX)
		return NULL;
	file_size = self->file->maxPos;
	if (file_size < 0 || pos > (PID_TYPE)file_size) {
		fprintf(stderr, "UDBRecords: record position is beyond end of file\n");
		JFile_close(self->file);
		return NULL;
	}
	if (pos == (PID_TYPE)file_size)
		return NULL;
	if ((PID_TYPE)file_size - pos < sizeof(UDBRecordHeader)) {
		fprintf(stderr, "UDBRecords: truncated record header\n");
		JFile_close(self->file);
		return NULL;
	}
	if (!UDBRecord_headerAtBoundary_(self->file, pos, &persisted_header))
		return NULL;

	return UDBRecords_recordAtKnownPosition_(self, pos);
}

int UDBRecords_removeRecord_(UDBRecords *self, UDBRecord *record)
{
	PID_TYPE pos;
	if (NULL == self || NULL == record || NULL == self->file ||
		record->file != self->file)
		return 0;
	pos = UDBRecord_pos(record);
	if (!UDBRecord_remove(record))
		return 0;

	if ((!self->firstEmptyPos) ||
		(pos && pos < self->firstEmptyPos)) {
		if (!UDBRecords_firstEmptyRecordPosAtKnownPosition_(self, pos))
			return 0;
	}
	return 1;
}

void UDBRecords_moveRecord_toPos_(UDBRecords *self, UDBRecord *record, PID_TYPE pos)
{
	if (NULL == self || NULL == self->file || NULL == record ||
		record->file != self->file)
		return;
	(void)UDBRecord_moveToPos_(record, pos);
}

void UDBRecords_show(UDBRecords *self)
{
	UDBRecord *record;
	if (NULL == self)
		return;
	record = UDBRecords_firstRecord(self);
	printf("UDB Records:\n");
	if (record)
	{	
		for (;;)
		{
			UDBRecord_show(record);
			if (!UDBRecords_nextRecord(self)) break;
		}
	}
}
