/*
 * VFIJournalError.h
 *
 *  Created on: 12-Jul-2014
 *      Author: vinnoth_k1
 */

#ifndef VFIJOURNALERROR_H_
#define VFIJOURNALERROR_H_

#ifndef SUCCESS
#define    SUCCESS    0x00000000
#endif

#define    VFI_JOURNAL_BUSINESSDAY_EMPTY        0x00090001
#define    VFI_JOURNAL_MERCHANT_NUM_UNKNOWN     0x00090002
#define    VFI_JOURNAL_PRIMARY_KEY_EMPTY        0x00090003
#define    VFI_JOURNAL_INVALID_OFFSET        	0x00090004
#define    VFI_JOURNAL_INTERNAL_ERROR        	0x00090005
#define    VFI_JOURNAL_BATCH_EMPTY_ERROR        0x00090006
#define    VFI_JOURNAL_INVALID_TIME_ERROR       0x00090007

#endif /* VFIJOURNALERROR_H_ */
