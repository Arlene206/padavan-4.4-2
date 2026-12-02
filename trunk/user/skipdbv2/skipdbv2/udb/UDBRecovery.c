/* Coordinated two-file validation and crash recovery for UDB. */
#include "UDBInternal.h"
#include "UDBIndexInternal.h"
#include <stdio.h>
#include <errno.h>
#include <stdlib.h>

/*
 * UDB's commit marker makes the two-file transaction atomic only when both
 * data streams journal their writes and hard-sync both journals and data files.
 * A FILE flush without fsync cannot protect a marker transition from power loss.
 */
static int UDB_transactionPersistenceEnabled_(UDB *self)
{
	return self != NULL && self->index != NULL && self->records != NULL &&
		self->index->file != NULL && self->records->file != NULL &&
		self->index->file->journalingOn && self->records->file->journalingOn &&
		self->index->file->fullSync && self->records->file->fullSync;
}

int UDB_streamsOpen_(UDB *self)
{
	return UDB_transactionPersistenceEnabled_(self) &&
		self->commitMarker.file != NULL && !ferror(self->commitMarker.file) &&
		self->index->file->file != NULL && !ferror(self->index->file->file) &&
		self->index->file->log != NULL && !ferror(self->index->file->log) &&
		self->records->file->file != NULL && !ferror(self->records->file->file) &&
		self->records->file->log != NULL && !ferror(self->records->file->log);
}

/* Overflow-checked growth for the startup-only set of unindexed PIDs. */
static int UDB_appendUnindexedPid_(PID_TYPE **pids, size_t *count,
                                  size_t *capacity, PID_TYPE pid)
{
	PID_TYPE *resized;
	size_t next_capacity;

	if (pids == NULL || count == NULL || capacity == NULL ||
		*count > *capacity || (*capacity != 0 && *pids == NULL))
		return 0;
	if (*count == *capacity) {
		if (*capacity == 0) {
			next_capacity = 16;
		} else {
			if (*capacity > (size_t)-1 / 2)
				return 0;
			next_capacity = *capacity * 2;
		}
		if (next_capacity > (size_t)-1 / sizeof(**pids))
			return 0;
		resized = (PID_TYPE *)realloc(*pids,
			next_capacity * sizeof(**pids));
		if (resized == NULL)
			return 0;
		*pids = resized;
		*capacity = next_capacity;
	}
	(*pids)[(*count)++] = pid;
	return 1;
}

static int UDB_comparePids_(const void *left, const void *right)
{
	PID_TYPE a = *(const PID_TYPE *)left;
	PID_TYPE b = *(const PID_TYPE *)right;
	return (a > b) - (a < b);
}

/*
 * Reconcile every nonzero PID-index entry with the physical record chain
 * before exposing the database. Some low-level UDBRecord callers append rows
 * without allocating an index PID; those unindexed rows are valid, but every
 * mapping that does exist must resolve to exactly one live row with the same
 * PID. This is O(data file + index file) once at startup; indexed reads remain
 * O(1).
 */
static int UDB_validateIndexRecordBindings_(UDB *self)
{
	long pid_count;
	PID_TYPE pid;
	size_t matched_mappings = 0, indexed_mappings = 0;
	size_t unindexed_count = 0, unindexed_capacity = 0, i;
	PID_TYPE *unindexed_pids = NULL;
	UDBRecord *record;

	if (!UDB_streamsOpen_(self))
		return 0;
	pid_count = UDBIndex_pidCount(self->index);
	if (pid_count <= 0)
		goto invalid;

	record = UDBRecords_firstRecord(self->records);
	while (record != NULL) {
		if (!UDBRecord_isEmpty(record)) {
			PID_TYPE row_pid = UDBRecord_pid(record);

			if (row_pid == 0)
				goto invalid;
			/* Low-level rows still occupy their caller-assigned physical PID. */
			if (row_pid > self->index->maxPid)
				self->index->maxPid = row_pid;
			/*
			 * Validate any index slot that exists. A zero mapping is reusable
			 * only when no live physical row already owns that PID.
			 */
			if (row_pid < (PID_TYPE)pid_count) {
				PID_TYPE mapped_pos = UDBIndex_posForPid_(self->index, row_pid);

				if (NULL == self->index->file ||
					NULL == self->index->file->file ||
					ferror(self->index->file->file) ||
					feof(self->index->file->file))
					goto invalid;
				if (mapped_pos == 0) {
					if (!UDB_appendUnindexedPid_(&unindexed_pids,
						&unindexed_count, &unindexed_capacity, row_pid))
						goto invalid;
					UDBIndex_removeHole_(self->index, row_pid);
				} else {
					if (mapped_pos != UDBRecord_pos(record) ||
						matched_mappings == (size_t)-1)
						goto invalid;
					++matched_mappings;
				}
			} else {
				if (!UDB_appendUnindexedPid_(&unindexed_pids,
					&unindexed_count, &unindexed_capacity, row_pid))
					goto invalid;
			}
		}
		record = UDBRecords_nextRecord(self->records);
	}
	if (!UDB_streamsOpen_(self))
		goto invalid;

	/* Nonzero mappings are checked against physical positions above. Sort the
	 * remaining unindexed PIDs once so duplicate raw rows fail closed in
	 * O(n log n), without changing the O(1) indexed runtime lookup path. */
	if (unindexed_count > 1) {
		qsort(unindexed_pids, unindexed_count, sizeof(*unindexed_pids),
			UDB_comparePids_);
		for (i = 1; i < unindexed_count; ++i) {
			if (unindexed_pids[i] == unindexed_pids[i - 1]) {
				fprintf(stderr, "UDB: duplicate unindexed physical PID; refusing startup\n");
				goto invalid;
			}
		}
	}

	for (pid = 1; pid < (PID_TYPE)pid_count; ++pid) {
		PID_TYPE mapped_pos = UDBIndex_posForPid_(self->index, pid);

		if (NULL == self->index->file ||
					NULL == self->index->file->file ||
					ferror(self->index->file->file) ||
					feof(self->index->file->file))
			goto invalid;
		if (mapped_pos != 0) {
			if (indexed_mappings == (size_t)-1)
				goto invalid;
			++indexed_mappings;
		}
	}
	/* A nonzero mapping without one matching physical row is corruption. */
	if (indexed_mappings != matched_mappings)
		goto invalid;
	free(unindexed_pids);
	return 1;

invalid:
	free(unindexed_pids);
	fprintf(stderr, "UDB: PID index does not match the physical record chain; refusing startup\\n");
	return 0;
}

void UDB_open(UDB *self)
{
	const char *artifact_paths[4];
	int marker, recovering, marker_created = 0;

	if (NULL == self)
		return;
	/*
	 * A child JFile can fail closed without updating the parent's cached flag.
	 * Validate an apparently-open database before preserving UDB_open's
	 * idempotent fast path; UDB_isOpen closes a stale parent so recovery below
	 * can reopen both files and the commit marker as one persistence unit.
	 */
	if (self->isOpen && UDB_isOpen(self))
		return;
	if (NULL == self->commitMarker.path || NULL == self->index ||
		NULL == self->records || NULL == self->index->file ||
		NULL == self->records->file)
		return;
	/* Reject unsafe modes before creating/opening marker, data, or journal files. */
	if (!UDB_transactionPersistenceEnabled_(self)) {
		fprintf(stderr, "UDB: coordinated transactions require journaling and full sync on both files\n");
		return;
	}

	artifact_paths[0]=self->index->file->path;
	artifact_paths[1]=self->index->file->logPath;
	artifact_paths[2]=self->records->file->path;
	artifact_paths[3]=self->records->file->logPath;
	errno=0;
	if(UDBCommitMarker_open(&self->commitMarker,0)!=0){
		int artifacts;
		if(errno!=ENOENT)return;
		artifacts=UDBCommitMarker_artifactsExist(artifact_paths,4);
		if(artifacts!=0){
			fprintf(stderr,"UDB: commit marker is missing while database artifacts exist\n");
			return;
		}
		if(UDBCommitMarker_open(&self->commitMarker,1)!=0)return;
		marker_created=1;
	}
	/* Establish a durable clean marker before creating any database artifacts. */
	if (marker_created && UDBCommitMarker_write(&self->commitMarker, 0) != 0) {
		UDB_close(self);
		return;
	}
	/* Persist the marker's directory entry before either data artifact is created. */
	if (marker_created &&
		UDBCommitMarker_syncParentDirectory(self->commitMarker.path) != 0) {
		UDB_close(self);
		return;
	}
	marker = UDBCommitMarker_read(&self->commitMarker);
	if (marker == -1 && UDBCommitMarker_artifactsAreEmpty(artifact_paths,4)) {
		/* Recover a crash during first-time marker initialization only. */
		if (UDBCommitMarker_write(&self->commitMarker, 0) == 0)
			marker = UDBCommitMarker_read(&self->commitMarker);
	}
	if (marker < 0) {
		fprintf(stderr, "UDB: invalid or empty commit marker; refusing startup\n");
		UDB_close(self);
		return;
	}
	recovering = (marker == 1);
	self->index->file->deferLogReplay = recovering;
	self->records->file->deferLogReplay = recovering;

	/* Validate both durable journals before opening either database file. */
	if (recovering &&
		(!UDBCommitMarker_verifyJournal(self->index->file->logPath) ||
		 !UDBCommitMarker_verifyJournal(self->records->file->logPath))) {
		fprintf(stderr, "UDB: committed transaction journal is incomplete or corrupt\n");
		UDB_close(self);
		return;
	}

	/* With no durable transaction marker, discard both journals before open. */
	if (!recovering) {
		if (JFile_clipLog(self->index->file) != 0 ||
			JFile_clipLog(self->records->file) != 0) {
			UDB_close(self);
			return;
		}
	}

	if (!UDBIndex_open(self->index)) {
		UDB_close(self);
		return;
	}
	UDBRecords_open(self->records);
	if (!UDB_streamsOpen_(self)) {
		UDB_close(self);
		return;
	}

	if (recovering) {
		/* Replay both files without deleting either recovery journal. */
		if (!JFile_applyLogToFile(self->index->file) ||
			!UDB_streamsOpen_(self) ||
			!JFile_applyLogToFile(self->records->file) ||
			!UDB_streamsOpen_(self)) {
			UDB_close(self);
			return;
		}

		/* Both files are now durable; disarm recovery before journal cleanup. */
		if (UDBCommitMarker_write(&self->commitMarker, 0) != 0) {
			UDB_close(self);
			return;
		}
		if (JFile_clipLog(self->index->file) != 0 ||
			JFile_clipLog(self->records->file) != 0) {
			UDB_close(self);
			return;
		}

		self->index->file->deferLogReplay = 0;
		self->records->file->deferLogReplay = 0;
		if (!UDBIndex_finishOpening(self->index) ||
			!UDBRecords_finishOpening(self->records) ||
			!UDB_streamsOpen_(self)) {
			UDB_close(self);
			return;
		}
	}

	/* Expose only a database whose durable PID mappings match its physical rows. */
	if (!UDB_validateIndexRecordBindings_(self)) {
		UDB_close(self);
		return;
	}

	/* Persist directories containing data, commit marker, and both journals. */
	if (UDBCommitMarker_syncParentDirectory(self->path) != 0 ||
		UDBCommitMarker_syncParentDirectory(self->commitMarker.path) != 0 ||
		UDBCommitMarker_syncParentDirectory(self->index->file->logPath) != 0 ||
		UDBCommitMarker_syncParentDirectory(self->records->file->logPath) != 0) {
		UDB_close(self);
		return;
	}
	self->isOpen = 1;
}
