/* SkipDB prefix scans and prefix-bound cursor iteration. */
#include "SkipDBInternal.h"
#include <stdio.h>
#include <string.h>

static int SkipDB_keyHasPrefix_(Datum key, Datum prefix,
					int strip_cstring_terminator)
{
	size_t prefix_len;
	if (prefix.size == 0 || NULL == prefix.data)
		return 0;

	/*
	 * Datum has only a pointer and a byte count; it carries no string/binary
	 * tag. The legacy API opts into CString compatibility, while the _bytes
	 * API always compares the complete length-delimited span.
	 */
	prefix_len = prefix.size;
	if (strip_cstring_terminator && prefix.data[prefix_len - 1] == 0)
		prefix_len--;

	if (key.size < prefix_len)
		return 0;
	return prefix_len == 0 ||
		(key.data != NULL && memcmp(key.data, prefix.data, prefix_len) == 0);
}

static void SkipDB_list_prefixWithPolicy_(SkipDB *self, Datum k, void *ctx,
						 skipdb_list_callback callback,
						 int strip_cstring_terminator)
{
	SkipDBCursor *cursor;
	SkipDBRecord *record;
	long steps = 0, max_steps;
	if (NULL == self || NULL == callback || k.size == 0 || NULL == k.data ||
		!SkipDB_isOpen(self) || NULL == self->udb || NULL == self->udb->index)
		return;
	cursor = SkipDB_createCursor(self);
	if (NULL == cursor)
		return;
	max_steps = UDBIndex_pidCount(self->udb->index);
	if (max_steps <= 0) {
		fprintf(stderr, "SkipDB: invalid PID index length during prefix scan\n");
		SkipDB_close(self);
		SkipDBCursor_release(cursor);
		return;
	}
	record = SkipDBCursor_goto_(cursor, k);
	while (record) {
		Datum key;
		if (++steps > max_steps) {
			fprintf(stderr, "SkipDB: cycle or invalid link during prefix scan\n");
			SkipDB_close(self);
			break;
		}
		key = SkipDBRecord_keyDatum(record);
		if (!SkipDB_keyHasPrefix_(key, k, strip_cstring_terminator))
			break;
		callback(self, record, ctx);
		record = SkipDBCursor_next(cursor);
	}
	SkipDBCursor_release(cursor);
}

void SkipDB_list_prefix(SkipDB *self, Datum k, void *ctx,
				skipdb_list_callback callback)
{
	SkipDB_list_prefixWithPolicy_(self, k, ctx, callback, 1);
}

void SkipDB_list_prefix_bytes(SkipDB *self, Datum k, void *ctx,
				      skipdb_list_callback callback)
{
	SkipDB_list_prefixWithPolicy_(self, k, ctx, callback, 0);
}

static SkipDBRecord *SkipDB_list_nextWithPolicy_(SkipDB *self, Datum k,
						  SkipDBCursor *cursor,
						  int strip_cstring_terminator)
{
	SkipDBRecord *record;
	Datum key;
	if (NULL == self || NULL == cursor || k.size == 0 || NULL == k.data ||
		cursor->sdb != self)
		return NULL;
	record = SkipDBCursor_next(cursor);
	if (record) {
		key = SkipDBRecord_keyDatum(record);
		if (!SkipDB_keyHasPrefix_(key, k, strip_cstring_terminator))
			return NULL;
	}
	return record;
}

SkipDBRecord *SkipDB_list_next(SkipDB *self, Datum k, SkipDBCursor *cursor)
{
	return SkipDB_list_nextWithPolicy_(self, k, cursor, 1);
}

SkipDBRecord *SkipDB_list_next_bytes(SkipDB *self, Datum k, SkipDBCursor *cursor)
{
	return SkipDB_list_nextWithPolicy_(self, k, cursor, 0);
}

static SkipDBRecord *SkipDB_list_firstWithPolicy_(SkipDB *self, Datum k,
						   SkipDBCursor **pcur,
						   int strip_cstring_terminator)
{
	SkipDBCursor *cursor;
	SkipDBRecord *record;
	Datum key;
	if (pcur)
		*pcur = NULL;
	if (NULL == self || NULL == pcur || k.size == 0 || NULL == k.data ||
		!SkipDB_isOpen(self))
		return NULL;
	cursor = SkipDB_createCursor(self);
	if (NULL == cursor)
		return NULL;
	*pcur = cursor;
	record = SkipDBCursor_goto_(cursor, k);
	if (NULL == record)
		return NULL;
	key = SkipDBRecord_keyDatum(record);
	if (SkipDB_keyHasPrefix_(key, k, strip_cstring_terminator))
		return record;
	return SkipDB_list_nextWithPolicy_(self, k, cursor,
						   strip_cstring_terminator);
}

SkipDBRecord *SkipDB_list_first(SkipDB *self, Datum k, SkipDBCursor **pcur)
{
	return SkipDB_list_firstWithPolicy_(self, k, pcur, 1);
}

SkipDBRecord *SkipDB_list_first_bytes(SkipDB *self, Datum k,
					      SkipDBCursor **pcur)
{
	return SkipDB_list_firstWithPolicy_(self, k, pcur, 0);
}
