/* UDBRecords lifecycle, startup validation, and journal delegation. */
#include "UDB.h"
#include "../jfile/JFileInternal.h"
#include "UDBRecordInternal.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>
#include <sys/types.h>

/* Shared readiness check for the records data stream and its journal. */
static int UDBRecords_hasReadyStreams_(UDBRecords *self)
{
	return self != NULL && self->file != NULL &&
		JFile_validateStreamPair_(self->file) &&
		self->file->file != NULL && self->file->log != NULL;
}

/* Clear reusable record cursors when a JFile is opened or rebound. */
static void UDBRecords_resetCursor_(UDBRecord *record)
{
	if (record == NULL)
		return;
	record->pos = 0;
	memset(&record->header, 0, sizeof(record->header));
	if (record->data != NULL)
		UArray_setSize_(record->data, 0);
}

void UDBRecords_open(UDBRecords *self)
{
	if (NULL == self || NULL == self->file ||
		NULL == self->record || NULL == self->firstEmptyRecord)
		return;
	JFile_open(self->file);
	if (!UDBRecords_hasReadyStreams_(self) || self->file->deferLogReplay)
		return;
	(void)UDBRecords_finishOpening(self);
}

int UDBRecords_finishOpening(UDBRecords *self)
{
	long data_size;
	if (NULL == self || !UDBRecords_hasReadyStreams_(self) ||
		NULL == self->record || NULL == self->firstEmptyRecord)
		return 0;

	/*
	 * A closed UDB can be rebound to another path while retaining the same
	 * JFile object. Its old cursor positions and payload caches do not belong
	 * to the newly opened database and must not survive startup validation.
	 */
	UDBRecords_resetCursor_(self->record);
	UDBRecords_resetCursor_(self->firstEmptyRecord);
	self->firstEmptyPos = 0;

	data_size = JFile_setPositionToEnd(self->file);
	if (data_size < 0 ||
		(data_size > 0 && (size_t)data_size < sizeof(PID_TYPE))) {
		fprintf(stderr, "UDBRecords: truncated first-empty metadata header\n");
		JFile_close(self->file);
		return 0;
	}

	if (data_size == 0) {
		/* Position zero stores the first-empty-record offset. */
		JFile_begin(self->file);
		if (!UDBRecords_firstEmptyRecordPos_(self, 0)) {
			/* JFile_fwrite may already have closed the journal on rollback failure. */
			JFile_close(self->file);
			return 0;
		}
		/* Materialize the initial metadata header before it is read below;
		 * the normal journal replay only runs during the next open. */
		JFile_commitToFile(self->file);
		if (!UDBRecords_hasReadyStreams_(self))
			return 0;
	}

	UDBRecord_setJFile_(self->record, self->file);
	UDBRecord_setJFile_(self->firstEmptyRecord, self->file);

	/* Treat the persisted offset as a hint, never as proof of a record
	 * boundary. A corrupt offset can land inside payload bytes that happen
	 * to look like an empty header and cause compaction to overwrite data.
	 * Walk the validated physical chain to recover the first real hole. */
	(void)UDBRecords_firstEmptyRecordPos(self);
	{
		UDBRecord *first_empty = UDBRecords_findFirstEmptyRecord(self);
		if (!UDBRecords_hasReadyStreams_(self))
			return 0;
		if (first_empty) {
			self->firstEmptyPos = UDBRecord_pos(first_empty);
			self->firstEmptyRecord->header = first_empty->header;
			UDBRecord_setPos_(self->firstEmptyRecord, self->firstEmptyPos);
		} else {
			self->firstEmptyPos = 0;
		}
	}
	return UDBRecords_hasReadyStreams_(self);
}

int UDBRecords_isUncommitted(UDBRecords *self)
{
	if (NULL == self || NULL == self->file)
		return 0;
	return JFile_needsSync(self->file);
}

void UDBRecords_close(UDBRecords *self)
{
	if (NULL != self)
		JFile_close(self->file);
}

void UDBRecords_begin(UDBRecords *self)
{
	if (UDBRecords_hasReadyStreams_(self))
		JFile_begin(self->file);
}

void UDBRecords_preCommit(UDBRecords *self)
{
	if (self && self->file)
		JFile_commitToLog(self->file);
}

void UDBRecords_commit(UDBRecords *self)
{
	if (self && self->file)
		(void)JFile_applyLogToFile(self->file);
}

/*
 * Truncation is safe only when the retained prefix ends at a physical record
 * boundary, every discarded row is empty, and no persisted free-list hint
 * points into the discarded suffix.
 */
static int UDBRecords_truncateSuffixIsEmpty_(UDBRecords *self, off_t target)
{
	UDBRecord probe = {0};
	UDBRecordHeader first_empty_header;
	PID_TYPE cursor = (PID_TYPE)sizeof(PID_TYPE);
	PID_TYPE target_pos, persisted_first_empty = 0;
	long old_pos, old_max;
	int target_seen = 0;
	int valid = 0;

	if (!UDBRecords_hasReadyStreams_(self) || JFile_needsSync(self->file) ||
		target < (off_t)sizeof(PID_TYPE) ||
		target > (off_t)self->file->maxPos)
		return 0;

	target_pos = (PID_TYPE)target;
	old_pos = self->file->pos;
	old_max = self->file->maxPos;

	/* Read persisted metadata; never trust the mutable in-memory cache. */
	JFile_setPosition_(self->file, 0);
	if (JFile_fread(self->file, (unsigned char *)&persisted_first_empty,
			sizeof(PID_TYPE), 1) != 1) {
		self->file->pos = old_pos;
		self->file->maxPos = old_max;
		JFile_close(self->file);
		return 0;
	}
	self->file->pos = old_pos;
	self->file->maxPos = old_max;

	if (persisted_first_empty != 0 &&
		(persisted_first_empty >= target_pos ||
		 !UDBRecord_headerAtBoundary_(self->file, persisted_first_empty,
				&first_empty_header) ||
		 first_empty_header.tag != RECORD_TAG_EMPTY))
		goto done;

	probe.file = self->file;
	while (cursor < (PID_TYPE)old_max) {
		PID_TYPE extent;

		if (cursor == target_pos)
			target_seen = 1;
		if (cursor > target_pos)
			goto done;

		probe.pos = cursor;
		if (!UDBRecord_readHeaderAtKnownPosition_(&probe)) {
			JFile_close(self->file);
			return 0;
		}
		extent = UDBRecord_totalSize(&probe);
		if (extent == 0 || extent > (PID_TYPE)old_max - cursor) {
			JFile_close(self->file);
			return 0;
		}
		if (cursor >= target_pos && probe.header.tag != RECORD_TAG_EMPTY)
			goto done;
		cursor += extent;
	}

	if (cursor == target_pos)
		target_seen = 1;
	valid = target_seen && cursor == (PID_TYPE)old_max;

done:
	if (self->file->file != NULL) {
		self->file->pos = old_pos;
		self->file->maxPos = old_max;
	}
	return valid;
}

int UDBRecords_truncate_(UDBRecords *self, off_t size)
{
	if (NULL == self || NULL == self->file || size < 0 ||
		size > (off_t)LONG_MAX ||
		!UDBRecords_truncateSuffixIsEmpty_(self, size))
		return 0;
	JFile_truncate_(self->file, size);
	return UDBRecords_hasReadyStreams_(self) &&
		self->file->maxPos == (long)size;
}
