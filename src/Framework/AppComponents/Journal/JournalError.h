/*
 * JournalError.h
 *
 *  Created on: 12-Jul-2014
 *      Author: vinnoth_k1
 */

#ifndef JOURNALERROR_H_
#define JOURNALERROR_H_

#ifndef SUCCESS
#define    SUCCESS    0x00000000
#endif

#define    JOURNAL_DB_OPEN_ERROR                0x00070001
#define    JOURNAL_DB_CLOSE_ERROR               0x00070002
#define    JOURNAL_TABLE_CREATION_ERROR         0x00070003
#define    JOURNAL_FIELD_DEFINITION_EMPTY       0x00070004
#define    JOURNAL_FIELD_DATA_EMPTY             0x00070005
#define    JOURNAL_NAME_EMPTY                   0x00070006
#define    JOURNAL_PRIMARY_KEY_VALUE_UNKNOWN    0x00070007
#define    JOURNAL_NO_MATCHING_RECORD_FOUND     0x00070008
#define    JOURNAL_UPDATE_RECORD_FAILED         0x00070009
#define    JOURNAL_APPEND_RECORD_FAILED         0x0007000A
#define    JOURNAL_READ_RECORD_FAILED           0x0007000B
#define    JOURNAL_INTERNAL_ERROR               0x0007000C
#define    JOURNAL_NAME_RETRIEVE_FAILED         0x0007000D
#define    JOURNAL_DELETE_FAILED                0x0007000E
#define    JOURNAL_QUERY_EMPTY                	0x0007000F

#endif /* JOURNALERROR_H_ */
