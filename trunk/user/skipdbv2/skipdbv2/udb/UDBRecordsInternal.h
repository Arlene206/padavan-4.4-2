/* Internal UDB free-list persistence helpers. */
#ifndef UDB_RECORDS_INTERNAL_DEFINED
#define UDB_RECORDS_INTERNAL_DEFINED 1
#include "UDBRecords.h"
/* Only call after validating or constructing the target physical boundary. */
/* Cache lookup after the public accessor has validated firstEmptyPos. */
UDBRecord *UDBRecords_firstEmptyRecordAtKnownPosition_(UDBRecords *self);
int UDBRecords_firstEmptyRecordPosAtKnownPosition_(UDBRecords *self,
                                                   PID_TYPE pos);
/*
 * Use only for positions derived from the PID index or a validated physical
 * record cursor. Arbitrary externally supplied offsets use recordAtPos_().
 */
UDBRecord *UDBRecords_recordAtKnownPosition_(UDBRecords *self, PID_TYPE pos);
/*
 * Use only with a record returned from the trusted free-list cache or a
 * validated physical cursor; arbitrary pointers must use recordAfter_().
 */
UDBRecord *UDBRecords_recordAfterKnownPosition_(UDBRecords *self,
                                                UDBRecord *record);
#endif
