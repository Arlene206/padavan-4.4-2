/* Internal UDB record persistence helpers. */
#ifndef UDB_RECORD_INTERNAL_DEFINED
#define UDB_RECORD_INTERNAL_DEFINED 1
#include "UDBRecord.h"
/* Only call after validating or constructing the target physical extent. */
int UDBRecord_saveHeaderAtKnownPosition_(UDBRecord *self);
/* Read a row header only after its physical position has been validated. */
int UDBRecord_readHeaderAtKnownPosition_(UDBRecord *self);
/* PID-index/cursor validated row; arbitrary public positions use readDatum(). */
Datum UDBRecord_readDatumAtKnownPosition_(UDBRecord *self);
#endif
