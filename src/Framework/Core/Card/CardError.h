/*
 * CardError.h
 *
 *  Created on: Jul 17, 2014
 *      Author: kasin1
 */

#ifndef CARDERROR_H_
#define CARDERROR_H_

#define    CARD_SUCCESS                     0x00000000 // Approved
#define    CARD_UNKNOWN                     0x00040001
#define    CARD_DECLINED                    0x00040002
#define    CARD_READ_ERROR                  0x00040003
#define    CARD_BAD_DATA                    0x00040004
#define    CARD_BAD_TRACK2                  0x00040005
#define    CARD_BAD_LUHN                    0x00040006
#define    CARD_EXPIRED                     0x00040007
#define    CARD_MANDATE_DATA_MISSING        0x00040008
#define    CARD_PROCESS_AS_CHIP             0x00040009
#define    CARD_TECHNOLOGY_NOT_SUPPORTED    0x0004000A
#define    CARD_CT_FRAMEWORK_INIT_FAILED    0x0004000B
#define    CARD_CHIP_NOT_INITIALIZED        0x0004000C
#define    CARD_CHIP_APPLICATION_BLOCKED    0x0004000D
#define    CARD_CHIP_NO_APPLICATION         0x0004000E
#define    CARD_CHIP_MSR_FALLBACK           0x0004000F
#define    CARD_NOT_SUPPORTED               0x00040010
#define    CARD_INTERNAL_ERROR              0x00040011
#define    CARD_TIME_OUT                    0x00040012
#define    CARD_USER_ABORT                  0x00040013
#define    CARD_BACKSPC_PRESSED             0x00040014
#define    CARD_BAD_PAN_LENGTH              0x00040015
#define    CARD_REMOVED_ERROR               0x00040016
#define    CARD_MANUAL_ENTRY_NOT_ALLOWED    0x00040017

#define    CARD_CTLS_MSR_FALLBACK           0x00040018
#define    CARD_CTLS_RETAP                  0x00040019
#define    CARD_USE_OTHER_CARD              0x0004001A
#define    CARD_AID_NOT_SUPPORTED           0x0004001B
#define    CARD_FOUND                       0x0004001C
#define    CARD_PIN_ENTRY_TIME_OUT          0x0004001D
#define    CARD_PIN_ENTRY_CANCEL            0x0004001E
#define    CARD_CEILING_LIMIT_EXECEED       0x0004001F
#define    CARD_INVALID_DATE                0x00040020
#define    CARD_INVALID_PIN_LENGTH          0x00040021
#define    CARD_BLOCKED                     0x00040022
#define    CARD_CTLS_CHIP_ONLY_FALLBACK     0x00040023
#define    CARD_CTLS_RETAP_SEEPHONE         0x00040024

#endif /* CARDERROR_H_ */
