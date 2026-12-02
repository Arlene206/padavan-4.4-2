/* Internal UDB free-list persistence helpers. */
#ifndef UDB_RECORDS_INTERNAL_DEFINED
#define UDB_RECORDS_INTERNAL_DEFINED 1
#include "UDBRecords.h"
/* Only call after validating or constructing the target physical boundary. */
int UDBRecords_firstEmptyRecordPosAtKnownPosition_(UDBRecords *self,
                                                   PID_TYPE pos);
#endif
