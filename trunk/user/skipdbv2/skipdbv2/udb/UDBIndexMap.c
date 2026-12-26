/* Fixed-width PID-to-record offset mapping operations. */
#include "UDBIndexInternal.h"
#include "../jfile/JFileInternal.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

/* Reserve free-list capacity before zeroing a mapping in the journal. */
static int UDBIndex_prepareReleaseHole_(UDBIndex *self, PID_TYPE pid)
{
	List *holes;
	size_t required;
	long existing;

	if (!UDBIndex_isValid_(self) || pid == 0)
		return 0;
	holes = self->holes;
	if (!List_hasValidStorage_(holes))
		return 0;

	existing = List_indexOf_(holes, (void *)pid);
	if (existing >= 0)
		return 1;

	if (holes->size >= (size_t)-1 / sizeof(void *))
		return 0;
	required = holes->size + 1;
	List_preallocateToSize_(holes, required);
	return List_hasValidStorage_(holes) &&
		holes->items != NULL &&
		required <= holes->memSize / sizeof(void *);
}

/* Compute a seek-safe byte offset for one fixed-width PID slot. */
int UDBIndex_offsetForPid_(PID_TYPE pid, size_t *offset)
{
	if (NULL == offset ||
		pid > (PID_TYPE)-1 / sizeof(UDBIndexEntry))
		return 0;
	*offset = (size_t)pid * sizeof(UDBIndexEntry);
	if (*offset > (size_t)LONG_MAX)
		return 0;
	/* The complete fixed-width slot must fit within signed file offsets. */
	return sizeof(UDBIndexEntry) <= (size_t)LONG_MAX - *offset;
}


int UDBIndex_transactionMappingForPid_(UDBIndex *self, PID_TYPE pid,
	PID_TYPE *pos, PID_TYPE *size, int *has_record)
{
	UDBIndexPendingMapping *pending;

	if (!UDBIndex_isValid_(self) || pos == NULL ||
		size == NULL || has_record == NULL)
		return -1;
	if (pid == 0 || !self->transactionActive)
		return 0;
	pending = (UDBIndexPendingMapping *)PHash_at_(self->pendingMappings,
		(void *)pid);
	if (pending == NULL)
		return 0;
	*pos = pending->pos;
	*size = pending->size;
	*has_record = pending->hasRecord;
	return 1;
}

int UDBIndex_setPendingRecordSize_(UDBIndex *self, PID_TYPE pid, PID_TYPE size)
{
	UDBIndexPendingMapping *pending;

	if (!UDBIndex_isValid_(self) || !self->transactionActive || pid == 0)
		return 0;
	pending = (UDBIndexPendingMapping *)PHash_at_(self->pendingMappings,
		(void *)pid);
	if (pending == NULL || pending->pos == 0 || size > (PID_TYPE)LONG_MAX)
		return 0;
	pending->size = size;
	pending->hasRecord = 1;
	return 1;
}

PID_TYPE UDBIndex_posForPid_(UDBIndex *self, PID_TYPE pid)
{
	UDBIndexEntry entry;
	size_t file_size, offset;
	long previous_file_pos, previous_max_pos, read_end_pos;
	PID_TYPE pending_pos = 0, pending_size = 0;
	int pending_has_record = 0, pending_mapping;
	int read_ok;

	if (!UDBIndex_hasStreams_(self) || self->file->maxPos < 0 ||
		!UDBIndex_offsetForPid_(pid, &offset))
		return 0;

	file_size = (size_t)self->file->maxPos;
	if (offset > file_size ||
		file_size - offset < sizeof(UDBIndexEntry))
		return 0;

	previous_file_pos = self->file->pos;
	previous_max_pos = self->file->maxPos;
	entry.pos = 0;
	JFile_setPosition_(self->file, (long)offset);
	errno = 0;
	read_ok = JFile_fread(self->file, (unsigned char *)&entry,
			      sizeof(UDBIndexEntry), 1) == 1;
	read_end_pos = self->file->pos;
	/* Mapping lookup is observational; do not leak its internal seek. */
	self->file->pos = previous_file_pos;
	self->file->maxPos = previous_max_pos;
	if (!read_ok) {
		/*
		 * A new PID has no physical index slot until its transaction commits.
		 * Treat only a zero-byte EOF for a reserved or pending PID as expected;
		 * a partial slot or an EOF in a committed mapping is corruption.
		 */
		pending_mapping = UDBIndex_transactionMappingForPid_(self, pid,
			&pending_pos, &pending_size, &pending_has_record);
		if (errno == 0 && pending_mapping >= 0 &&
			self->transactionActive && self->file->file != NULL &&
			!ferror(self->file->file) && feof(self->file->file) &&
			read_end_pos == (long)offset &&
			(pending_mapping == 1 || UDBIndex_hasReservation_(self, pid))) {
			clearerr(self->file->file);
			return 0;
		}
		JFile_closeAfterPersistenceFailure_(self->file, errno ? errno : EIO);
		return 0;
	}

	return entry.pos;
}


int UDBIndex_setPos_forPid_(UDBIndex *self, PID_TYPE pos, PID_TYPE pid)
{
	UDBIndexEntry entry;
	PID_TYPE old_pos = 0;
	long previous_file_pos, previous_max_pos;
	size_t offset;
	int was_reserved = 0;

	if (!UDBIndex_hasStreams_(self) || self->file->maxPos < 0 ||
		self->file->maxPos % (long)sizeof(UDBIndexEntry) != 0 ||
		!UDBIndex_offsetForPid_(pid, &offset) ||
		pos > (PID_TYPE)LONG_MAX ||
		(pos != 0 && pos < (PID_TYPE)sizeof(PID_TYPE)) ||
		(pid == 0 && pos != 0))
		return 0;

	/*
	 * A newly reserved slot can extend the logical journaled length before
	 * its entry reaches the data file. EOF therefore means "not mapped yet"
	 * for this transaction-owned PID; hard read errors remain fatal.
	 */
	{
		PID_TYPE pending_size = 0;
		int pending_has_record = 0;
		int pending_result = UDBIndex_transactionMappingForPid_(self, pid,
			&old_pos, &pending_size, &pending_has_record);
		(void)pending_size;
		(void)pending_has_record;
		if (pending_result < 0)
			return 0;
		if (pending_result == 0) {
			old_pos = UDBIndex_posForPid_(self, pid);
			/* A hard read error remains fatal; reserved-PID EOF is handled below. */
			if (NULL == self->file->file || ferror(self->file->file))
				return 0;
		}
	}
	was_reserved = UDBIndex_hasReservation_(self, pid);
	/* Never manufacture mappings or free PIDs from an arbitrary unmapped slot. */
	if (pid != 0 && old_pos == 0 && !was_reserved)
		return 0;

	/* A failed free-list allocation must not leave a zero mapping in the log. */
	if (pos == 0 && pid != 0 && (old_pos != 0 || was_reserved) &&
		!UDBIndex_prepareReleaseHole_(self, pid))
		return 0;

	{
		UDBIndexPendingMapping *pending = NULL;
		int pending_created = 0;

		/* Reserve an overlay entry before journaling so OOM cannot lose it later. */
		if (self->transactionActive && pid != 0) {
			pending = (UDBIndexPendingMapping *)PHash_at_(self->pendingMappings,
				(void *)pid);
			if (pending == NULL) {
				pending = (UDBIndexPendingMapping *)calloc(1, sizeof(*pending));
				if (pending == NULL)
					return 0;
				pending->pos = old_pos;
				PHash_at_put_(self->pendingMappings, (void *)pid, pending);
				if (PHash_at_(self->pendingMappings, (void *)pid) != pending) {
					free(pending);
					return 0;
				}
				pending_created = 1;
			}
		}

		previous_file_pos = self->file->pos;
		previous_max_pos = self->file->maxPos;
		entry.pos = pos;
		JFile_setPosition_(self->file, (long)offset);
		if (JFile_fwrite(self->file, (unsigned char *)&entry,
				 sizeof(UDBIndexEntry), 1) != 1) {
			self->file->pos = previous_file_pos;
			self->file->maxPos = previous_max_pos;
			if (pending_created) {
				PHash_removeKey_(self->pendingMappings, (void *)pid);
				free(pending);
			}
			return 0;
		}

		if (pos == 0) {
			if (pid != 0 && (old_pos != 0 || was_reserved)) {
				if (!UDBIndex_releasePid_(self, pid)) {
					if (pending_created) {
						PHash_removeKey_(self->pendingMappings, (void *)pid);
						free(pending);
					}
					return 0;
				}
			} else {
				UDBIndex_unreservePid_(self, pid);
			}
		} else {
			UDBIndex_forgetPid_(self, pid);
		}
		if (pending != NULL) {
			pending->pos = pos;
			pending->size = 0;
			pending->hasRecord = 0;
		}
	}
	return 1;
}

long UDBIndex_pidCount(UDBIndex *self)
{
	long end_pos, previous_file_pos, previous_max_pos;

	if (!UDBIndex_hasStreams_(self))
		return -1;
	previous_file_pos = self->file->pos;
	previous_max_pos = self->file->maxPos;
	end_pos = JFile_setPositionToEnd(self->file);
	/* A count query must not move the caller's active index cursor. */
	self->file->pos = previous_file_pos;
	self->file->maxPos = previous_max_pos;
	if (end_pos < 0 ||
		end_pos % (long)sizeof(UDBIndexEntry) != 0)
		return -1;
	return end_pos / (long)sizeof(UDBIndexEntry);
}


void UDBIndex_show(UDBIndex *self)
{
	long pid_count = UDBIndex_pidCount(self);
	PID_TYPE pid;

	printf("UDBIndex: (pid/pos)\n\n");
	if (pid_count < 0) {
		printf("  unable to read PID index length\n\n");
		return;
	}

	for (pid = 0; pid < (PID_TYPE)pid_count; pid++) {
		PID_TYPE pos = UDBIndex_posForPid_(self, pid);
		printf("  %i -> %i\n", (int)pid, (int)pos);
	}
	printf("\n");
}


