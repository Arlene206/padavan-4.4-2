/*#io
UDB ioDoc(
		docCopyright("Steve Dekorte", 2004)
		docLicense("BSD revised")
		docObject("UDB")    
		docDescription("")
		*/

#include "UDBInternal.h"
#include <stdio.h>

PID_TYPE UDB_nextPid(UDB *self)
{
	return UDB_isOpen(self) && self->index
		? UDBIndex_nextPid(self->index) : 0;
}

PID_TYPE UDB_allocPid(UDB *self)
{
	return UDB_isInTransaction(self) && self->index
		? UDBIndex_allocPid(self->index) : 0;
}

void UDB_show(UDB *self)
{
	UDBRecord *record;

	if (!UDB_isOpen(self) || NULL == self->records)
		return;
	record = UDBRecords_firstRecord(self->records);
	printf("UDB Records:\n");
	
	while (record)
	{
		UDBRecord_show(record);
		record = UDBRecords_nextRecord(self->records);
	}
	/* A failed low-level cursor read closes its JFile; reconcile the parent. */
	(void)UDB_isOpen(self);
}

void UDB_showIndex(UDB *self)
{
	if (!UDB_isOpen(self) || NULL == self->index)
		return;
	UDBIndex_show(self->index);
	(void)UDB_isOpen(self);
}
