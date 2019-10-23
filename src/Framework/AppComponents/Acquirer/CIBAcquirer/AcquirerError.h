//  AcquirerErrorCodes.h
//  VrX
//
//  Created by Munikrishna R on 7/8/14.
//
//
#ifndef ACQUIRER_ERROR_CODES_H_
#define ACQUIRER_ERROR_CODES_H_

#define    SEC_INIT_ERROR                        0x00020001
#define    SEC_HOST_CONFIG_ERROR                 0x00020002
#define    ACQUIRER_CONFIG_ERROR                 0x00020003
#define    TERMINAL_CONFIG_ERROR                 0x00020004
#define    SEC_GENERATE_MAC_ERROR                0x00020005
#define    SEC_VERIFY_MAC_ERROR                  0x00020006
#define    MSG_HDR_CONVERSION_ERROR              0x00020007
#define    MSG_ID_NOT_SUPPORTED_ERROR            0x00020008
#define    BITMAP_NOT_DEFINED_ERROR              0x00020009
#define    MSG_BUFFER_NULL_ERROR                 0x0002000A
#define    MSG_PACK_ERROR                        0x0002000B
#define    MSG_UNPACK_ERROR                      0x0002000C
#define    GET_RESPONSE_DATA_ERROR               0x0002000D
#define    BASE_RESPONSE_VALIDATION_ERROR        0x0002000E
#define    INVALID_RESPONSE_ERROR                0x0002000F
#define    SEC_UPDATE_SPONSORER_KEY_ERROR        0x00020010
#define    SEC_UPDATE_ACQUIRER_KEY_ERROR         0x00020011
#define    SEC_UPDATE_MASTER_KEY_ERROR           0x00020012
#define    SEC_UPDATE_SESSION_KEY_ERROR          0x00020013
#define    SEC_KVC_KEK_ERROR                     0x00020014
#define    SEC_ENCRYPTION_ERROR                  0x00020015
#define    SEC_DECRYPTION_ERROR                  0x00020016
#define    CONFIG_DLD_INVALID_TAG                0x00020017
#define    CONFIG_DLD_LOAD_ERROR                 0x00020018
#define    CONFIG_DLD_FORMAT_ERROR               0x00020019
#define    CONFIG_CAPK_IMPL_ERROR                0x0002001A
#define    MERCHANT_CONFIG_ERROR                 0x0002001B
#define    REVERSAL_DECLINED                     0x0002001C
#define    MANDATORY_FIELD_MISSING               0x0002001D
#define    CONFIG_IMPLEMENTATION_ERROR           0x0002001E
#define    ADVICE_DECLINED                       0x0002001F
#define    SEC_GET_KEY_DATA_PPID_ERROR           0x00020020
#define    CONFIG_EMVCT_IMPL_ERROR               0x00020021
#define    CONFIG_EMVCTLS_IMPL_ERROR             0x00020022
#define    CONFIG_ACQ_TABLE_UPDATE_ERROR         0x00020023
#define    CONFIG_MERCHANT_TABLE_UPDATE_ERROR    0x00020024
#define    RKI_REQUIRED_ERROR                    0x00020025
#define    KI_MISSING_ERROR                      0x00020026
#define    SETTELMENT_ERROR						 0x00020027
#define    CLEAR_REVERSAL_ERROR					 0x00020028
#define    INVALID_RECEIPT_NUMBER		    	 0x00020029//--aelshal
#define    TXN_ALREADY_VOIDED					 0x0002002A//--aelshal
#define    TXN_CANNOT_BE_VOIDED			 	 	 0x0002002B//--aelshal
#define    CANCEL_TXN					 	 	 0x0002002C//--aelshal
#endif
