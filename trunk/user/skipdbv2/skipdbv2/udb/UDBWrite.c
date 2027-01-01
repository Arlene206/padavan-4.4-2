/* UDB append, replacement, and removal operations. */
#include "UDBInternal.h"
#include "../jfile/JFileInternal.h"
#include "UDBIndexInternal.h"
#include "UDBRecordInternal.h"
#include "UDBRecordsInternal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include <sys/stat.h>


/* Tombstone a journal-only row using the extent captured when it was appended. */
static int UDB_tombstonePendingRecord_(UDB *self, PID_TYPE pid,
	PID_TYPE pos, PID_TYPE size)
{
	UDBRecord *staged;

	if (self == NULL || self->records == NULL || self->records->file == NULL ||
		self->records->record == NULL ||
		pos < (PID_TYPE)sizeof(PID_TYPE) || pos > (PID_TYPE)LONG_MAX ||
		size > (PID_TYPE)LONG_MAX)
		return 0;

	/* Reuse the shared cursor so a cached payload is invalidated with the tag. */
	staged = self->records->record;
	UDBRecord_setJFile_(staged, self->records->file);
	UDBRecord_setPos_(staged, pos);
	staged->header.tag = RECORD_TAG_EMPTY;
	staged->header.pid = pid;
	staged->header.size = size;
	if (!UDBRecord_saveHeaderAtKnownPosition_(staged))
		return 0;
	if ((!self->records->firstEmptyPos || pos < self->records->firstEmptyPos) &&
		!UDBRecords_firstEmptyRecordPosAtKnownPosition_(self->records, pos))
		return 0;
	return 1;
}

static int UDB_rollbackJournalAppend(JFile *file, long log_start,
                                      long old_pos, long old_max_pos)
{
	if (NULL == file)
		return 0;
	if (file->journalingOn) {
		if (file->log && log_start >= 0 &&
			fflush(file->log) == 0 &&
			ftruncate(fileno(file->log), (off_t)log_start) == 0 &&
			fseek(file->log, log_start, SEEK_SET) == 0) {
			clearerr(file->log);
			file->pos = old_pos;
			file->maxPos = old_max_pos;
			return 1;
		}
	} else if (file->file && old_pos == old_max_pos &&
		ftruncate(fileno(file->file), (off_t)old_max_pos) == 0 &&
		fseek(file->file, old_pos, SEEK_SET) == 0) {
		clearerr(file->file);
		file->pos = old_pos;
		file->maxPos = old_max_pos;
		return 1;
	}

	/* A failed rollback makes the whole data/journal pair unsafe to reuse. */
	JFile_closeAfterPersistenceFailure_(file, errno);
	return 0;
}

static int UDB_append_withPid_(UDB *self, Datum d, PID_TYPE pid)
{
	UDBRecord *record;
	JFile *record_file;
	long old_max_pos, log_start = -1;

	if (NULL == self || !self->isOpen || !self->withinTransaction ||
		NULL == self->records || NULL == self->index || pid == 0 ||
		(d.size > 0 && NULL == d.data))
		return 0;
	record_file = self->records->file;
	if (NULL == record_file || NULL == record_file->file ||
		NULL == record_file->log || record_file->maxPos < 0)
		return 0;
	old_max_pos = record_file->maxPos;
	if (record_file->journalingOn) {
		if (fseek(record_file->log, 0, SEEK_END) != 0 ||
			(log_start = ftell(record_file->log)) < 0)
			return 0;
	}
	record = UDBRecords_newRecord(self->records);
	if (NULL == record)
		return 0;
	UDBRecord_pid_(record, pid);
	if (!UDBRecord_saveWithDatum_(record, d))
		return 0;
	if (!UDBIndex_setPos_forPid_(self->index, UDBRecord_pos(record), pid) ||
		!UDBIndex_setPendingRecordSize_(self->index, pid, (PID_TYPE)d.size)) {
		UDB_rollbackJournalAppend(record_file, log_start, old_max_pos,
			old_max_pos);
		return 0;
	}
	return 1;
}

PID_TYPE UDB_put_(UDB *self, Datum d) // returns pid
{
	PID_TYPE pid;
	if (NULL == self || (d.size > 0 && NULL == d.data) ||
		!UDB_isInTransaction(self))
		return 0;

	pid = UDBIndex_allocPid(self->index);
	if (pid == 0)
		return 0;
	if (!UDB_append_withPid_(self, d, pid)) {
		/* The PID remains transaction-reserved; abort so it cannot be reused
		 * while a failed append may have left partial journal state behind. */
		UDB_close(self);
		return 0;
	}
	return pid;
}

void UDB_at_put_(UDB *self, PID_TYPE pid, Datum d)
{
	PID_TYPE old_pos, staged_size = 0;
	int pending_mapping, staged_record = 0;
	UDBRecord *old_record;

	if (!UDB_isInTransaction(self))
		return;
	if (pid == 0 || (d.size > 0 && NULL == d.data)) {
		UDB_close(self);
		return;
	}

	/* The disk index is committed state; consult the transaction overlay first. */
	pending_mapping = UDBIndex_transactionMappingForPid_(self->index, pid,
		&old_pos, &staged_size, &staged_record);
	if (pending_mapping < 0) {
		UDB_close(self);
		return;
	}
	if (pending_mapping == 0)
		old_pos = UDBIndex_posForPid_(self->index, pid);
	if (old_pos == 0) {
		/* Only accept a PID actually reserved by the allocator. */
		if (!UDBIndex_isReservedPid_(self->index, pid)) {
			UDB_close(self);
			return;
		}
		if (!UDB_append_withPid_(self, d, pid))
			UDB_close(self);
		return;
	}

	if (pending_mapping > 0) {
		/* A prior append in this transaction is not yet readable from the data file. */
		if (!staged_record || !UDB_append_withPid_(self, d, pid) ||
			!UDB_tombstonePendingRecord_(self, pid, old_pos, staged_size))
			UDB_close(self);
		return;
	}

	old_record = UDBRecords_recordAtKnownPosition_(self->records, old_pos);
	if (NULL == old_record || UDBRecord_isEmpty(old_record) ||
		UDBRecord_pid(old_record) != pid) {
		UDB_close(self);
		return;
	}

	if (!UDB_append_withPid_(self, d, pid)) {
		/* This API has no status return; abort rather than silently partial-commit. */
		UDB_close(self);
		return;
	}

	/* The index now points at the new row; retire the superseded persisted row. */
	old_record = UDBRecords_recordAtKnownPosition_(self->records, old_pos);
	if (NULL == old_record || UDBRecord_isEmpty(old_record) ||
		UDBRecord_pid(old_record) != pid ||
		!UDBRecords_removeRecord_(self->records, old_record))
		UDB_close(self);
}
void UDB_removeAt_(UDB *self, PID_TYPE pid)
{
	PID_TYPE pos, size = 0;
	int pending_mapping, staged_record = 0;
	UDBRecord *record;

	if (!UDB_isInTransaction(self) || pid == 0)
		return;
	pending_mapping = UDBIndex_transactionMappingForPid_(self->index, pid,
		&pos, &size, &staged_record);
	if (pending_mapping < 0) {
		UDB_close(self);
		return;
	}
	if (pending_mapping > 0) {
		if (pos == 0)
			return;
		if (!staged_record || !UDB_tombstonePendingRecord_(self, pid, pos, size)) {
			UDB_close(self);
			return;
		}
	} else {
		record = UDB_recordAtPid_(self, pid);
		if (NULL == record)
			return;
		if (!UDBRecords_removeRecord_(self->records, record)) {
			UDB_close(self);
			return;
		}
	}
	if (!UDBIndex_setPos_forPid_(self->index, 0, pid)) {
		/* Leave the global marker uncommitted; reopening will discard this tx. */
		UDB_close(self);
	}
}
