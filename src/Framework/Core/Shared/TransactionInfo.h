/*
 * TransactionInfo.h
 *
 *  Created on: 01-Jul-2014
 *      Author: vinnoth_k1
 */

#ifndef TRANSACTIONINFO_H_
#define TRANSACTIONINFO_H_

// Transaction information is used to hold the occurrence of different state throughout the transaction

const long TXN_INFO_USER_ABORT              = (1L << 0);        // User entry cancelled
const long TXN_INFO_TIMEDOUT               	= (1L << 1);        // User entry timedout
const long TXN_INFO_CVM_ONLINE_PIN          = (1L << 2);        // Transaction requires online pin
const long TXN_INFO_CVM_OFFLINE_PIN			= (1L << 3);        // Transaction requires offline pin
const long TXN_INFO_CVM_SIGNATURE           = (1L << 4);        // Transaction requires signature verification
const long TXN_INFO_CVM_NO_CVM              = (1L << 5);        // Transaction requires signature verification
const long TXN_INFO_SIGNATURE_ACCEPTED      = (1L << 6);        // Transaction approved with signature
const long TXN_INFO_SIGNATURE_DECLINED      = (1L << 7);    	// Transaction declined due to signature failure
const long TXN_INFO_HOST_DECLINED           = (1L << 8);        // Transaction declined by host
const long TXN_INFO_HOST_APPROVED           = (1L << 9);       	// Transaction approved by host
const long TXN_INFO_CARD_APPROVED_Y1        = (1L << 10);      	// Transaction approved by card during 1AC
const long TXN_INFO_CARD_APPROVED_Y3        = (1L << 11);    	// Transaction approved by card during 2AC
const long TXN_INFO_CARD_DECLINED_Z1        = (1L << 12);    	// Transaction declined by card during 1AC
const long TXN_INFO_CARD_DECLINED_Z3        = (1L << 13);    	// Transaction declined by card during 2AC
const long TXN_INFO_TIP_ADJUST_ALLOWED      = (1L << 14);     	// Tip adjust is allowed for this transaction
const long TXN_INFO_COMPLETED_OFFLINE       = (1L << 15);       // Transaction processed offline
const long TXN_INFO_COMPLETED_ONLINE        = (1L << 16);       // Transaction processed online
const long TXN_INFO_CARD_INTERNAL_ERROR     = (1L << 17);       // Card internal error
const long TXN_INFO_REVERSAL     			= (1L << 18);       // Transaction has to be reversed
const long TXN_INFO_REPEAT_REVERSAL     	= (1L << 19);       // Transaction has to be send as repeat reversal
const long TXN_INFO_VOIDED         			= (1L << 20);       // Transaction is voided
const long TXN_INFO_TIP_ADJUSTED        	= (1L << 21);       // Transaction is adjusted
const long TXN_INFO_ADVICE                  = (1L << 22);       // Transaction has to be send as advice
const long TXN_INFO_REPEAT_ADVICE           = (1L << 23);       // Transaction has to be send as repeat advice
const long TXN_INFO_EARLY_EMV               = (1L << 24);       // Transaction is performed as EARLY EMV
const long TXN_INFO_CARD_FALLBACK_CT        = (1L << 25);       // Transaction is processed in CT fallback mode
const long TXN_INFO_CARD_FALLBACK_CTLS      = (1L << 26);       // Transaction is processed in CTLS fallback mode
const long TXN_INFO_CTLS_MSD                = (1L << 27);       // ctls msd mode
const long TXN_INFO_ABOVE_LIMIT             = (1L << 28);       // Above floor limit
const long TXN_INFO_EFB_APPROVED		    = (1L << 29);		// Transaction approved in EFB mode
const long TXN_INFO_PWR_FAIL                = (1L << 30);       // Power failed transaction indicator

// Settlement information
const long TXN_SETTLEMENT_INFO_REPEAT_SETTLEMENT       = (1L << 0); // Transaction is repeat Settlement
const long TXN_SETTLEMENT_SWITCH_TOTALS_BALANCED       = (1L << 1); // Switch Totals Balanced after the settlement
const long TXN_SETTLEMENT_SWITCH_TOTALS_NOT_BALANCED   = (1L << 2); // Switch Totals Not Balanced after the settlement
const long TXN_SETTLEMENT_SWITCH_TOTALS_NOT_AVAILABLE  = (1L << 3); // Switch Totals Not Balanced after the settlement
const long TXN_SETTLEMENT_ALREADY_SETTLED              = (1L << 4); // Switch Has Already Settled the batch
const long TXN_SETTLEMENT_PRINT_TOTALS                 = (1L << 5); // Print Totals only when response is received from Host.
const long TXN_SETTLEMENT_FAILED                       = (1L << 6); // batch settlement failed

// Acquirer information
const long TXN_INFO_COMMS_FAILURE           = (1L << 0);       // Transaction has to be send as repeat advice
const long TXN_INFO_ONLINE_ATTEMPTED        = (1L << 1);       // Transaction went online
const long TXN_INFO_CONNECT_FAILED          = (1L << 2);       // Connect error
const long TXN_INFO_SEND_FAILED           	= (1L << 3);       // Send error
const long TXN_INFO_RECEIVE_FAILED          = (1L << 4);       // Receive error
const long TXN_INFO_DISCONNECT_FAILED       = (1L << 5);       // Disconnect error
const long TXN_INFO_SOCKET_ERROR           	= (1L << 6);       // Socket error
const long TXN_INFO_NO_CABLE_ERROR          = (1L << 7);       // Socket error

// Print information
const long TXN_INFO_DESERIALIZED            		= (1L << 0);       // To indicate duplicate receipt
const long TXN_INFO_ACTIVATE_RECEIPT        		= (1L << 1);       // To activate receipt
const long TXN_INFO_OFFLINE_INDICATOR       		= (1L << 2);       // To indicate offline indicator
const long TXN_INFO_ACTIVATE_MERCHANT_RISK_BANNER	= (1L << 3);	   // To indicate Merchant risk banner
const long TXN_INFO_DELETED							= (1L << 4);
const long TXN_INFO_REVERSAL_RECEIPT				= (1L << 5);	   // To indicate its a reversal
const long TXN_INFO_CLEAR_OFFLINE_RECEIPT			= (1L << 6);	   // To indicate its a clear offline

// Transaction Category Information
const long TXN_INFO_CATEGORY_ADMIN      	= (1L << 0);       // To indicate Category of the transaction

// Application suggestion to card
const long TXN_INFO_REQUEST_AAC          	= (1L << 0);       // Request AAC to card
const long TXN_INFO_REQUEST_TC          	= (1L << 1);       // Request TC to card
const long TXN_INFO_REQUEST_TRQC          	= (1L << 2);       // Request TRQC to card

#endif /* TRANSACTIONINFO_H_ */
