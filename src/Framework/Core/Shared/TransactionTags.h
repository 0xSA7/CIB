/*
 * Tags.h
 *
 *  Created on: 05-Jun-2014
 *      Author: vinnoth_k1
 */

#ifndef TAGS_TXN_H_
#define TAGS_TXN_H_
/* Use EMV Tag Id if present else maintain the sequence*/
//Transaction Data Container

#define TAG_TXN_TIP_AMOUNT 					"\x1E\x01"
#define TAG_TXN_TRN_STATUS 		    		"\x1E\x02"
#define TAG_TXN_TRN_SEQNUM 					"\x1E\x03"
#define TAG_TXN_TRN_STATE  					"\x1E\x04"
#define TAG_TXN_CASHBACK_AMT  				"\x1E\x05"
#define TAG_TXN_SURCHARGE_AMT  				"\x1E\x06"
#define TAG_TXN_TOTAL_AMT  					"\x1E\x07"
#define TAG_TXN_AMOUNTDEC_PLACES 			"\x1E\x08"
#define TAG_TXN_ACCOUNT_TYPE  				"\x1E\x09"
#define TAG_TXN_DATE_TIME 					"\x1E\x0A"
#define TAG_TXN_HOST_RESPONSE_CODE  		"\x1E\x0B"
#define TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT  "\x1E\x0C"
#define TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT  "\x1E\x0D"
#define TAG_TXN_CARD_DATA 					"\x1E\x0E"
#define TAG_TXN_MERCHANT_DATA  				"\x1E\x0F"
#define TAG_TXN_ACQUIRER_DATA  				"\x1E\x10"
#define TAG_TXN_TRN_TYPE  					"\x1E\x11"
#define TAG_TXN_BASE_AMT  					"\x1E\x12"
#define TAG_TXN_PIN_STATUS 					"\x1E\x13"
#define TAG_TXN_SERVER_ID                	"\x1E\x14"
#define TAG_TXN_DE72_BAD_TAG_DATA			"\x1E\x15"
#define TAG_TXN_TRN_NAME                	"\x1E\x16"
#define TAG_TXN_INFO                    	"\x1E\x17"
#define TAG_TXN_HOST_DECISION               "\x1E\x18"
#define TAG_TXN_MASK_FORMAT_MERCH_COPY      "\x1E\x19"
#define TAG_TXN_MASK_FORMAT_CUST_COPY       "\x1E\x1A"
#define TAG_TXN_BATCH_TOTALS                "\x1E\x1B"
#define TAG_TXN_RESULT   		            "\x1E\x1C"
#define TAG_TXN_ID                			"\x1E\x1D"
#define TAG_TXN_PARENT_ID                   "\x1E\x1E"
#define TAG_TXN_CHILD_ID                    "\x1E\x1F"
#define TAG_TXN_HOST_ICC_RESPONSE           "\x1E\x20"
#define TAG_TXN_PARENT_TXN_TYPE  			"\x1E\x21"
#define TAG_TXN_USER_ID					    "\x1E\x22"
#define TAG_TXN_DE39_DATA        			"\x1E\x23"
#define TAG_TXN_JOURNAL_TYPE                "\x1E\x24"
#define TAG_TXN_VARIATION_AMOUNT            "\x1E\x25"
#define TAG_TXN_RETRIEVAL_METHOD            "\x1E\x26"
#define TAG_TXN_SETTLEMENT_INFO             "\x1E\x27"
#define TAG_TXN_ISO_RESPONSE_CODE           "\x1E\x28"
#define TAG_TXN_DISPLAY_STATUS_TEXT         "\x1E\x29"
#define TAG_TXN_DISPLAY_ADDITIONAL_STATUS_TEXT  "\x1E\x2A"
#define TAG_TXN_RECEIPT_STATUS_TEXT          	"\x1E\x2B"
#define TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT  "\x1E\x2C"
#define TAG_TXN_RECEIPT_INFO  				"\x1E\x2D"
#define TAG_CONFIG_DOWNLOAD_TYPE 			"\x1E\x2E"
#define TAG_TXN_SECONDARY_INFO				"\x1E\x2F"
#define TAG_TXN_ERROR_CODE              	"\x1E\x30"
#define TAG_TXN_RECEIPT_HEADER              "\x1E\x31"
#define TAG_TXN_RECEIPT_FOOTER              "\x1E\x32"
#define TAG_TXN_HOST_TOTALS                 "\x1E\x33"
#define TAG_TXN_RECEIPT_TYPE                 "\x1E\x34"
#define TAG_TXN_FULL_PAN                    "\x1E\x35"
#define TAG_TXN_CURRENCY_NAME               "\x1E\x36"
#define TAG_TXN_APPL_SUGGESTION         	"\x1E\x37"
#define TAG_TXN_MASK_EXPIRY_DATE            "\x1E\x38"
#define TAG_TXN_PARENT_TOTAL_AMT            "\x1E\x39"
#define TAG_TXN_PRINTER_ERROR_TEXT          "\x1E\x3A"
#define TAG_TXN_CUSTOMER_RECEIPT_PRINTED    "\x1E\x3B"
#define TAG_TXN_PARENT_TRX_INFO	            "\x1E\x3C"

#define TAG_TXN_INSTALLMENT_NAME	            "\x1E\x3D"
#define TAG_TXN_INSTALLMENT_FEES	            "\x1E\x3E"
#define TAG_TXN_INSTALLMENT_PERIOD	            "\x1E\x3F"
#define TAG_TXN_INSTALLMENT_BENEFICIARY         "\x1E\x40"

#define TAG_TXN_IS_DCC							"\x1E\x41"
#define TAG_TXN_TOTAL_DCC_AMT  					"\x1E\x42"
#define TAG_TXN_BASE_DCC_AMT  					"\x1E\x43"
#define TAG_TXN_DCC_CURRENCY_CODE				"\x1E\x44"

#define TAG_TXN_DCC_EXCHANGE_RATE				"\x1E\x45"
#define TAG_TXN_DCC_CONV_FEES					"\x1E\x46"
#define TAG_TXN_DCC_CURR_SYMBOL					"\x1E\x47"

#define TAG_TXN_DCC_DECIMAL						"\x1E\x48"

#define TAG_TXN_IS_QPS							"\x1E\x49"
#define TAG_TXN_IS_RETRY						"\x1E\x4A"


#define TAG_TXN_DCC_RES_MESSAGE					"\x1E\x4B"
#define TAG_TXN_IS_VOID							"\x1E\x4C"


#define TAG_TXN_FIELD_12							"\x1E\x4D"
#define TAG_TXN_FIELD_13							"\x1E\x4E"

#define TAG_TXN_ECR_REF_NUM							"\x1E\x4F"

#define TAG_TXN_INSTALLMENT_ADMIN_FEES	         "\x1E\x50" //aelshal 191222 add EPP Admin FEES

#define TAG_TXN_MPGS_KSN							"\x1E\x51"
#define TAG_TXN_MPGS_ENCRYPT_STATE					"\x1E\x52"
#define TAG_TXN_REF_NUM								"\x1E\x53"//--Abdelazim--150725--


//#define TAG_TXN_FIELD_14							"\x1E\x4F"

#define TAG_TXN_DATE 					            "\x1E\x60"
#define TAG_TXN_TIME 					            "\x1E\x61"

#define TAG_TXN_CARREFOUR				            "\x1E\x62"
#define TAG_TXN_INSTALLMENT_CANCEL_FEES			    "\x1E\x63"
#define TAG_TXN_DISCOUNT_AMT  			            "\x1E\x64"
#endif /* TAGS_TXN_H_ */
